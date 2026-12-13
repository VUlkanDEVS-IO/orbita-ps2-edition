using System.Buffers;
using System.Diagnostics;
using System.Net;
using System.Net.NetworkInformation;
using System.Net.Sockets;
using System.Text;
using System.Text.Json;
using Microsoft.Win32;

namespace DARKZserver;

internal static class Program
{
    [STAThread] private static void Main()
    {
        ApplicationConfiguration.Initialize();
        Application.Run(new ServerForm());
    }
}

internal sealed class ServerForm : Form
{
    private const int DiscoveryPort = 37919, TcpPort = 37920, MaxLineBytes = 8192;
    private static readonly Color Bg = Color.FromArgb(10, 13, 19), Side = Color.FromArgb(14, 18, 26);
    private static readonly Color CardColor = Color.FromArgb(21, 27, 37), CardAlt = Color.FromArgb(27, 35, 47);
    private static readonly Color Green = Color.FromArgb(16, 124, 64), Bright = Color.FromArgb(69, 205, 125);
    private static readonly Color Muted = Color.FromArgb(151, 164, 182);
    private readonly MicrosoftDeviceFlow _identity = new();
    private readonly CatalogCache _catalog = new();
    private readonly Dictionary<string, Button> _nav = new();
    private readonly Dictionary<string, Panel> _pages = new();
    private readonly Panel _host = new();
    private readonly Label _title = new(), _subtitle = new(), _accountState = new(), _deviceCode = new();
    private readonly Label _serverState = new(), _serverAddress = new(), _volumeValue = new(), _brightnessValue = new();
    private readonly Button _serverButton = new(), _loginButton = new(), _settingsLoginButton = new();
    private readonly TextBox _clientId = new(), _log = new();
    private readonly TrackBar _volume = new() { Minimum = 0, Maximum = 100, Value = 80, TickFrequency = 10 };
    private readonly TrackBar _brightness = new() { Minimum = 20, Maximum = 100, Value = 100, TickFrequency = 10 };
    private CancellationTokenSource? _stop, _authStop;
    private TcpListener? _tcp;
    private UdpClient? _udp;
    private int _clients;
    private volatile int _volumeSetting = 80, _brightnessSetting = 100;

    public ServerForm()
    {
        Text = "DARKZ"; MinimumSize = new Size(1040, 720); Size = new Size(1280, 820);
        StartPosition = FormStartPosition.CenterScreen; BackColor = Bg; ForeColor = Color.White;
        Font = new Font("Segoe UI", 9.5F);
        BuildShell(); BuildPages(); Navigate("Início"); RefreshAddress();
        FormClosing += async (_, _) => { _authStop?.Cancel(); await StopServerAsync(); _identity.Dispose(); };
    }

    private void BuildShell()
    {
        var root = new Panel { Dock = DockStyle.Fill, BackColor = Bg };
        var sidebar = new Panel { Dock = DockStyle.Left, Width = 224, BackColor = Side };
        var brand = new Label { Text = "DARKZ", AutoSize = true, ForeColor = Color.White, Font = new Font("Segoe UI Black", 25F, FontStyle.Bold), Location = new Point(22, 22) };
        var sub = new Label { Text = "XBOX EXPERIENCE  /  PS2", AutoSize = true, ForeColor = Muted, Font = new Font("Segoe UI", 7.5F, FontStyle.Bold), Location = new Point(24, 64) };
        sidebar.Controls.AddRange([brand, sub]);
        var nav = new FlowLayoutPanel { Location = new Point(12, 112), Size = new Size(200, 360), FlowDirection = FlowDirection.TopDown, WrapContents = false, BackColor = Side };
        foreach (var name in new[] { "Início", "Jogos", "Social", "Música", "Configurações" })
        {
            var b = new Button { Text = name, Tag = name, Size = new Size(192, 48), TextAlign = ContentAlignment.MiddleLeft, Padding = new Padding(16, 0, 0, 0), Margin = new Padding(0, 3, 0, 5), FlatStyle = FlatStyle.Flat, BackColor = Side, ForeColor = Muted, Font = new Font("Segoe UI Semibold", 10F), Cursor = Cursors.Hand };
            b.FlatAppearance.BorderSize = 0; b.Click += (_, _) => Navigate((string)b.Tag!); _nav[name] = b; nav.Controls.Add(b);
        }
        sidebar.Controls.Add(nav);
        var foot = new Label { Text = "●  PONTE LOCAL\n   PC  ↔  PS2 / OPL\n\nDARKZ  •  BUILD 56A", AutoSize = false, Size = new Size(190, 100), Location = new Point(20, 650), ForeColor = Bright, Font = new Font("Segoe UI Semibold", 8F) };
        sidebar.Controls.Add(foot);
        var main = new Panel { Dock = DockStyle.Fill, BackColor = Bg, Padding = new Padding(30, 22, 30, 24) };
        var top = new Panel { Dock = DockStyle.Top, Height = 76, BackColor = Bg };
        _title.Text = "Início"; _title.AutoSize = true; _title.Font = new Font("Segoe UI Semibold", 21F, FontStyle.Bold); _title.Location = new Point(0, 0);
        _subtitle.Text = "Seu espaço de jogos, mídia e conexão com o PS2."; _subtitle.AutoSize = true; _subtitle.ForeColor = Muted; _subtitle.Location = new Point(2, 42);
        var accountChip = new Label { Text = "◉  CONTA MICROSOFT", Size = new Size(190, 36), TextAlign = ContentAlignment.MiddleCenter, BackColor = CardColor, ForeColor = Color.Gainsboro, Anchor = AnchorStyles.Top | AnchorStyles.Right, Location = new Point(800, 8) };
        top.Controls.AddRange([_title, _subtitle, accountChip]);
        _host.Dock = DockStyle.Fill; main.Controls.Add(_host); main.Controls.Add(top);
        root.Controls.Add(main); root.Controls.Add(sidebar); Controls.Add(root);
    }

    private void BuildPages()
    {
        var home = Page();
        var hero = Card(0, 0, 900, 190, CardAlt);
        hero.Controls.Add(Label("DARKZ  /  CONNECTED GAMING", 24, 20, Bright, 8F, true));
        hero.Controls.Add(new Label { Text = "Seu console.\nSua biblioteca.\nSeu espaço.", AutoSize = true, Location = new Point(24, 48), ForeColor = Color.White, Font = new Font("Segoe UI Semibold", 22F, FontStyle.Bold) });
        hero.Controls.Add(Label("Uma experiência unificada entre Windows e PlayStation 2.", 28, 151, Muted));
        hero.Controls.Add(new Label { Text = "X", Size = new Size(116, 116), Location = new Point(738, 35), BackColor = Green, ForeColor = Color.White, TextAlign = ContentAlignment.MiddleCenter, Font = new Font("Segoe UI Black", 62F, FontStyle.Bold) });
        home.Controls.Add(hero);
        var account = Card(0, 210, 440, 218, CardColor);
        account.Controls.Add(Heading("CONTA MICROSOFT", 22, 18));
        account.Controls.Add(Label("Entre com sua conta Microsoft. O código será confirmado no celular ou PC.", 22, 52, Muted));
        _accountState.Text = "Não conectado"; _accountState.AutoSize = true; _accountState.Location = new Point(22, 94); _accountState.ForeColor = Color.White;
        _deviceCode.Text = "O código de acesso aparecerá após iniciar o login."; _deviceCode.AutoSize = false; _deviceCode.Size = new Size(390, 48); _deviceCode.Location = new Point(22, 119); _deviceCode.ForeColor = Bright;
        _loginButton.Text = "ENTRAR COM MICROSOFT"; _loginButton.SetBounds(22, 174, 218, 34); Style(_loginButton, Green); _loginButton.Click += LoginClicked;
        account.Controls.AddRange([_accountState, _deviceCode, _loginButton]); home.Controls.Add(account);
        var bridge = Card(458, 210, 442, 218, CardColor);
        bridge.Controls.Add(Heading("PONTE DARKZ / PS2", 22, 18));
        _serverState.Text = "●  SERVIDOR DESLIGADO"; _serverState.AutoSize = true; _serverState.Location = new Point(22, 62); _serverState.ForeColor = Muted; _serverState.Font = new Font("Segoe UI Semibold", 11F);
        _serverAddress.Text = "Endereço LAN: —"; _serverAddress.AutoSize = false; _serverAddress.Size = new Size(390, 42); _serverAddress.Location = new Point(22, 92); _serverAddress.ForeColor = Muted;
        _serverButton.Text = "LIGAR SERVIDOR LAN"; _serverButton.SetBounds(22, 154, 220, 40); Style(_serverButton, Green); _serverButton.Click += ToggleClicked;
        bridge.Controls.AddRange([_serverState, _serverAddress, _serverButton]); home.Controls.Add(bridge);
        home.Controls.Add(Info("O Windows é a ponte de rede. O DARKZserver não emula nem executa jogos.", 0, 446, 900, 58));
        _pages["Início"] = home;

        var games = Page(); var gameCard = Card(0, 0, 900, 250, CardColor);
        gameCard.Controls.Add(Heading("BIBLIOTECA E CATÁLOGO", 24, 24));
        gameCard.Controls.Add(new Label { Text = "Acesse o Xbox Cloud Gaming pelo navegador. A biblioteca nativa será preenchida quando houver uma fonte de catálogo suportada e validada.", AutoSize = false, Size = new Size(820, 60), Location = new Point(24, 66), ForeColor = Muted });
        var cloud = new Button { Text = "ABRIR XBOX CLOUD GAMING  ↗", Location = new Point(24, 146), Size = new Size(270, 44) }; Style(cloud, Green); cloud.Click += (_, _) => OpenUrl("https://www.xbox.com/pt-BR/play");
        gameCard.Controls.Add(cloud); gameCard.Controls.Add(Label("CATÁLOGO NATIVO: AGUARDANDO PROVEDOR", 24, 210, Color.FromArgb(226, 185, 106), 8F, true));
        games.Controls.Add(gameCard); games.Controls.Add(Info("Não exibimos jogos fictícios nem presumimos que todos os títulos da conta sejam compatíveis com nuvem.", 0, 270, 900, 58));
        _pages["Jogos"] = games;
        var social = Page(); social.Controls.Add(MessageCard("SOCIAL / AMIGOS", "A interface fica preparada nesta etapa. Lista de amigos, presença e chat online entram na etapa 56C, com serviço real e pareamento seguro.", "ETAPA 56C  •  NÃO CONECTADO")); _pages["Social"] = social;
        var music = Page(); music.Controls.Add(MessageCard("MÚSICA / MP3 PLAYER", "O player será conectado ao mecanismo de reprodução na etapa 56D. Ainda não há reprodução MP3 nem mixer independente de áudio nesta build.", "ETAPA 56D  •  PLAYER NÃO IMPLEMENTADO")); _pages["Música"] = music;

        var settings = Page();
        var auth = Card(0, 0, 900, 220, CardColor); auth.Controls.Add(Heading("AUTENTICAÇÃO MICROSOFT", 22, 18));
        auth.Controls.Add(Label("Client ID do aplicativo (cliente público Entra). O código será aberto no navegador.", 22, 54, Muted));
        _clientId.SetBounds(22, 100, 510, 34); _clientId.Text = LoadClientId(); _clientId.BackColor = Bg; _clientId.ForeColor = Color.White; _clientId.BorderStyle = BorderStyle.FixedSingle;
        _settingsLoginButton.Text = "ENTRAR / RENOVAR"; _settingsLoginButton.SetBounds(550, 99, 190, 36); Style(_settingsLoginButton, Green); _settingsLoginButton.Click += LoginClicked;
        var copy = new Button { Text = "COPIAR CÓDIGO", Location = new Point(22, 154), Size = new Size(160, 34) }; Style(copy, CardAlt);
        copy.Click += (_, _) => { if (_deviceCode.Text.Contains(':')) Clipboard.SetText(_deviceCode.Text); };
        auth.Controls.AddRange([_clientId, _settingsLoginButton, copy]); settings.Controls.Add(auth);
        var controls = Card(0, 240, 900, 220, CardColor); controls.Controls.Add(Heading("CONTROLES REMOTOS DO PS2", 22, 18));
        controls.Controls.Add(Label("Volume principal", 22, 64, Muted)); _volume.SetBounds(22, 88, 330, 42); _volume.BackColor = CardColor; _volumeValue.SetBounds(360, 97, 60, 24); _volumeValue.ForeColor = Color.White;
        controls.Controls.Add(Label("Brilho da interface DARKZ", 460, 64, Muted)); _brightness.SetBounds(460, 88, 330, 42); _brightness.BackColor = CardColor; _brightnessValue.SetBounds(800, 97, 60, 24); _brightnessValue.ForeColor = Color.White;
        _volume.ValueChanged += (_, _) => UpdateSettingLabels(); _brightness.ValueChanged += (_, _) => UpdateSettingLabels();
        controls.Controls.AddRange([_volume, _volumeValue, _brightness, _brightnessValue, Label("O brilho atua somente na interface DARKZ; não altera o sinal de vídeo da TV.", 22, 158, Muted)]);
        settings.Controls.Add(controls);
        var activity = Card(0, 480, 900, 160, CardColor); activity.Controls.Add(Heading("ATIVIDADE DA REDE", 22, 14));
        _log.SetBounds(22, 48, 850, 94); _log.Multiline = true; _log.ReadOnly = true; _log.ScrollBars = ScrollBars.Vertical; _log.BackColor = Bg; _log.ForeColor = Color.FromArgb(205, 218, 232); _log.BorderStyle = BorderStyle.None; _log.Font = new Font("Consolas", 8.5F);
        activity.Controls.Add(_log); settings.Controls.Add(activity); _pages["Configurações"] = settings;
        UpdateSettingLabels();
    }

    private static Panel Page() => new() { Dock = DockStyle.Fill, BackColor = Bg, AutoScroll = true };
    private static Panel Card(int x, int y, int w, int h, Color color) => new() { Location = new Point(x, y), Size = new Size(w, h), BackColor = color };
    private static Label Heading(string text, int x, int y) => Label(text, x, y, Color.White, 10F, true);
    private static Label Label(string text, int x, int y, Color color, float size = 9F, bool bold = false) => new() { Text = text, AutoSize = true, Location = new Point(x, y), ForeColor = color, Font = new Font(bold ? "Segoe UI Semibold" : "Segoe UI", size, bold ? FontStyle.Bold : FontStyle.Regular) };
    private static Control Info(string text, int x, int y, int w, int h) { var p = new Panel { Location = new Point(x, y), Size = new Size(w, h), BackColor = Color.FromArgb(24, 32, 43) }; p.Controls.Add(new Label { Text = text, AutoSize = false, Size = new Size(w - 32, h - 12), Location = new Point(16, 8), ForeColor = Muted }); return p; }
    private static Panel MessageCard(string title, string description, string status) { var p = Card(0, 0, 900, 230, CardColor); p.Controls.Add(Heading(title, 24, 24)); p.Controls.Add(new Label { Text = description, AutoSize = false, Size = new Size(820, 82), Location = new Point(24, 70), ForeColor = Muted }); p.Controls.Add(Label(status, 24, 174, Color.FromArgb(226, 185, 106), 8F, true)); return p; }
    private static void Style(Button b, Color color) { b.FlatStyle = FlatStyle.Flat; b.FlatAppearance.BorderSize = 0; b.BackColor = color; b.ForeColor = Color.White; b.Font = new Font("Segoe UI Semibold", 8.5F, FontStyle.Bold); b.Cursor = Cursors.Hand; }

    private void Navigate(string page)
    {
        if (!_pages.TryGetValue(page, out var panel)) return;
        _host.Controls.Clear(); _host.Controls.Add(panel); _title.Text = page;
        _subtitle.Text = page switch { "Início" => "Seu espaço de jogos, mídia e conexão com o PS2.", "Jogos" => "Biblioteca, favoritos e acesso ao catálogo oficial.", "Social" => "Amigos, conversas e presença.", "Música" => "Sua coleção de áudio e controles de reprodução.", _ => "Rede, conta, áudio e preferências do console." };
        foreach (var item in _nav) { var active = item.Key == page; item.Value.BackColor = active ? Color.FromArgb(26, 49, 39) : Side; item.Value.ForeColor = active ? Bright : Muted; }
    }

    private async void ToggleClicked(object? sender, EventArgs e)
    {
        _serverButton.Enabled = false;
        try { if (_stop is null) await StartServerAsync(); else await StopServerAsync(); }
        catch (Exception ex) { Log("Erro: " + ex.Message); await StopServerAsync(); }
        finally { _serverButton.Enabled = true; }
    }
    private Task StartServerAsync()
    {
        _stop = new CancellationTokenSource(); var token = _stop.Token;
        _tcp = new TcpListener(IPAddress.Any, TcpPort); _tcp.Start(16); _udp = new UdpClient(new IPEndPoint(IPAddress.Any, DiscoveryPort));
        _serverButton.Text = "PARAR SERVIDOR"; _serverButton.BackColor = Color.FromArgb(145, 48, 54);
        _serverState.Text = "●  SERVIDOR LAN ATIVO"; _serverState.ForeColor = Bright; RefreshAddress();
        Log($"LAN ativo. UDP {DiscoveryPort} / TCP {TcpPort}."); _ = AcceptLoopAsync(_tcp, token); _ = DiscoveryLoopAsync(_udp, token); return Task.CompletedTask;
    }
    private async Task StopServerAsync()
    {
        var cts = _stop; if (cts is null) return; _stop = null; cts.Cancel(); _tcp?.Stop(); _udp?.Close(); _tcp = null; _udp = null; cts.Dispose();
        _serverButton.Text = "LIGAR SERVIDOR LAN"; _serverButton.BackColor = Green; _serverState.Text = "●  SERVIDOR DESLIGADO"; _serverState.ForeColor = Muted; _serverAddress.Text = "Endereço LAN: —"; Log("Servidor parado."); await Task.CompletedTask;
    }

    private async void LoginClicked(object? sender, EventArgs e)
    {
        _loginButton.Enabled = false; _settingsLoginButton.Enabled = false; _authStop?.Cancel(); _authStop = new CancellationTokenSource(); var ct = _authStop.Token;
        try
        {
            var id = _clientId.Text.Trim(); SaveClientId(id);
            if (await _identity.TryRefreshAsync(id, ct)) { SetAuth("Sessão Microsoft renovada. Perfil Xbox ainda não validado.", "Sessão restaurada; refresh token protegido pelo DPAPI."); Log("Sessão Microsoft renovada."); return; }
            var device = await _identity.BeginAsync(id, ct);
            const string loginUrl = "https://www.microsoft.com/link";
            SetAuth("Aguardando confirmação da conta Microsoft…", "Código: " + device.UserCode + "  •  microsoft.com/link");
            Log("Código Microsoft solicitado. Abrindo microsoft.com/link no Chrome.");
            using var loginWindow = new DeviceLoginForm(device.UserCode, loginUrl);
            loginWindow.Show(this);
            OpenChrome(loginUrl);
            var token = await _identity.PollAsync(id, device, ct);
            if (!loginWindow.IsDisposed) loginWindow.Close();
            SetAuth("Microsoft autorizado. Perfil Xbox ainda não validado.", "Autorização concluída; refresh token protegido pelo DPAPI do Windows.");
            Log($"OAuth Microsoft concluído; access token válido por aproximadamente {token.ExpiresIn}s.");
        }
        catch (OperationCanceledException) { SetAuth("Login cancelado.", "Você pode iniciar uma nova tentativa."); }
        catch (Exception ex) { SetAuth("Falha no login: " + ex.Message, "Confira o Client ID e a configuração de aplicativo público."); Log("OAuth: " + ex.Message); }
        finally { _loginButton.Enabled = true; _settingsLoginButton.Enabled = true; }
    }
    private void SetAuth(string state, string code) { _accountState.Text = state; _deviceCode.Text = code; }

    private async Task AcceptLoopAsync(TcpListener listener, CancellationToken ct)
    {
        try { while (!ct.IsCancellationRequested) { var client = await listener.AcceptTcpClientAsync(ct); client.NoDelay = true; Interlocked.Increment(ref _clients); Ui(() => Log("Cliente LAN conectado.")); _ = HandleClientAsync(client, ct); } }
        catch (OperationCanceledException) { } catch (ObjectDisposedException) { } catch (SocketException) when (ct.IsCancellationRequested) { } catch (Exception ex) { Ui(() => Log("TCP: " + ex.Message)); }
    }
    private async Task HandleClientAsync(TcpClient client, CancellationToken ct)
    {
        using (client) { try { var stream = client.GetStream(); while (!ct.IsCancellationRequested && client.Connected) { var line = await ReadBoundedLineAsync(stream, MaxLineBytes, ct); if (line is null) break; await stream.WriteAsync(Encoding.UTF8.GetBytes(ProcessMessage(line) + "\n"), ct); } } catch (OperationCanceledException) { } catch (IOException) { } catch (Exception ex) { Ui(() => Log("Cliente: " + ex.Message)); } finally { Interlocked.Decrement(ref _clients); Ui(() => Log("Cliente desconectado.")); } }
    }
    private static async Task<string?> ReadBoundedLineAsync(NetworkStream stream, int limit, CancellationToken ct)
    {
        var rented = ArrayPool<byte>.Shared.Rent(limit);
        try { var count = 0; while (count < limit) { var read = await stream.ReadAsync(rented.AsMemory(count, 1), ct); if (read == 0) return count == 0 ? null : Encoding.UTF8.GetString(rented, 0, count); if (rented[count] == (byte)'\n') return Encoding.UTF8.GetString(rented, 0, count).TrimEnd('\r'); count++; } throw new InvalidDataException("Mensagem excedeu 8 KB."); }
        finally { ArrayPool<byte>.Shared.Return(rented); }
    }
    private string ProcessMessage(string line)
    {
        try
        {
            using var doc = JsonDocument.Parse(line); var root = doc.RootElement; var type = root.TryGetProperty("type", out var t) ? t.GetString() : null;
            return type switch
            {
                "HELLO" => JsonSerializer.Serialize(new { type = "HELLO_ACK", protocol = 1, server = "DARKZserver" }),
                "PING" => JsonSerializer.Serialize(new { type = "PONG", nonce = root.TryGetProperty("nonce", out var n) ? n.ToString() : "" }),
                "GET_STATUS" => JsonSerializer.Serialize(new { type = "STATUS", bridge = "ready", microsoft = _identity.IsAuthenticated ? "oauth_authorized" : "not_connected", xbox_profile = "not_implemented", catalog = "provider_not_connected", clients = Volatile.Read(ref _clients) }),
                "GET_PROFILE" => JsonSerializer.Serialize(new { type = "PROFILE", state = "not_implemented", reason = "OAuth Microsoft não equivale a um perfil Xbox validado." }),
                "GET_CATALOG" => CatalogPage(root),
                "GET_SETTINGS" => JsonSerializer.Serialize(new { type = "SETTINGS", volume = _volumeSetting, brightness = _brightnessSetting }),
                _ => JsonSerializer.Serialize(new { type = "NOT_IMPLEMENTED", message = "Operação indisponível nesta versão." })
            };
        }
        catch (JsonException) { return JsonSerializer.Serialize(new { type = "ERROR", message = "JSON inválido." }); }
    }
    private string CatalogPage(JsonElement root)
    {
        var offset = root.TryGetProperty("offset", out var o) && o.TryGetInt32(out var ov) ? ov : 0; var limit = root.TryGetProperty("limit", out var l) && l.TryGetInt32(out var lv) ? lv : 12;
        var games = _catalog.GetPage(offset, limit);
        return JsonSerializer.Serialize(new { type = "CATALOG_PAGE", offset, limit = Math.Clamp(limit, 1, 20), count = games.Count, source = "provider_not_connected", games, message = "Uma fonte Xbox autorizada/estável ainda precisa ser integrada." });
    }
    private async Task DiscoveryLoopAsync(UdpClient udp, CancellationToken ct)
    {
        try { while (!ct.IsCancellationRequested) { var packet = await udp.ReceiveAsync(ct); if (Encoding.ASCII.GetString(packet.Buffer).Trim() != "DARKZ_DISCOVER_V1") continue; var reply = Encoding.ASCII.GetBytes($"DARKZ_SERVER_V1|{GetLanAddress()}|{TcpPort}"); await udp.SendAsync(reply, packet.RemoteEndPoint, ct); Ui(() => Log($"Descoberta respondida para {packet.RemoteEndPoint.Address}.")); } }
        catch (OperationCanceledException) { } catch (ObjectDisposedException) { } catch (SocketException) when (ct.IsCancellationRequested) { } catch (Exception ex) { Ui(() => Log("UDP: " + ex.Message)); }
    }

    private static string ClientSettingsPath => Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), "DARKZserver", "client-id.txt");
    private static string LoadClientId() { try { return File.Exists(ClientSettingsPath) ? File.ReadAllText(ClientSettingsPath).Trim() : ""; } catch (IOException) { return ""; } }
    private static void SaveClientId(string value) { if (string.IsNullOrWhiteSpace(value)) return; Directory.CreateDirectory(Path.GetDirectoryName(ClientSettingsPath)!); File.WriteAllText(ClientSettingsPath, value.Trim()); }
    private void RefreshAddress() => _serverAddress.Text = $"Endereço LAN: {GetLanAddress()}  •  TCP {TcpPort}  •  UDP {DiscoveryPort}";
    private static string GetLanAddress()
    {
        foreach (var nic in NetworkInterface.GetAllNetworkInterfaces()) { if (nic.OperationalStatus != OperationalStatus.Up || nic.NetworkInterfaceType == NetworkInterfaceType.Loopback) continue; var ip = nic.GetIPProperties().UnicastAddresses.FirstOrDefault(x => x.Address.AddressFamily == AddressFamily.InterNetwork && !IPAddress.IsLoopback(x.Address)); if (ip is not null) return ip.Address.ToString(); }
        return "IP não encontrado";
    }
    private void UpdateSettingLabels() { _volumeSetting = _volume.Value; _brightnessSetting = _brightness.Value; _volumeValue.Text = _volumeSetting + "%"; _brightnessValue.Text = _brightnessSetting + "%"; }
    private void Log(string message) { if (!IsDisposed && _log.IsHandleCreated) _log.AppendText($"[{DateTime.Now:HH:mm:ss}] {message}{Environment.NewLine}"); }
    private void Ui(Action action) { if (!IsDisposed && IsHandleCreated) BeginInvoke(action); }
    private static void OpenUrl(string url) { try { Process.Start(new ProcessStartInfo(url) { UseShellExecute = true }); } catch (Exception ex) { MessageBox.Show("Não foi possível abrir o navegador: " + ex.Message, "DARKZ", MessageBoxButtons.OK, MessageBoxIcon.Warning); } }

    private static void OpenChrome(string url)
    {
        var candidates = new[]
        {
            Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.ProgramFiles), "Google", "Chrome", "Application", "chrome.exe"),
            Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.ProgramFilesX86), "Google", "Chrome", "Application", "chrome.exe"),
            Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), "Google", "Chrome", "Application", "chrome.exe")
        };
        string? chrome = candidates.FirstOrDefault(File.Exists);
        if (chrome is null)
        {
            try
            {
                using var key = Registry.LocalMachine.OpenSubKey(@"SOFTWARE\Microsoft\Windows\CurrentVersion\App Paths\chrome.exe")
                    ?? Registry.CurrentUser.OpenSubKey(@"SOFTWARE\Microsoft\Windows\CurrentVersion\App Paths\chrome.exe");
                chrome = key?.GetValue(null) as string;
            }
            catch { }
        }
        try
        {
            if (!string.IsNullOrWhiteSpace(chrome) && File.Exists(chrome))
                Process.Start(new ProcessStartInfo(chrome, "--new-window \"" + url + "\"") { UseShellExecute = false });
            else
                Process.Start(new ProcessStartInfo("chrome.exe", "--new-window \"" + url + "\"") { UseShellExecute = true });
        }
        catch
        {
            MessageBox.Show("O Google Chrome não foi encontrado. Instale-o ou abra manualmente: " + url, "DARKZ", MessageBoxButtons.OK, MessageBoxIcon.Warning);
        }
    }
}

internal sealed class DeviceLoginForm : Form
{
    private readonly string _url;
    public DeviceLoginForm(string code, string url)
    {
        _url = url;
        Text = "DARKZ • Conta Microsoft";
        FormBorderStyle = FormBorderStyle.FixedDialog;
        StartPosition = FormStartPosition.CenterScreen;
        ClientSize = new Size(620, 390);
        MaximizeBox = false; MinimizeBox = false;
        BackColor = Color.FromArgb(10, 13, 19); ForeColor = Color.White;
        Font = new Font("Segoe UI", 10F);

        var brand = new Label { Text = "DARKZ  /  CONTA MICROSOFT", AutoSize = true, Location = new Point(34, 24), ForeColor = Color.FromArgb(69, 205, 125), Font = new Font("Segoe UI Semibold", 9F, FontStyle.Bold) };
        var heading = new Label { Text = "Conecte sua conta", AutoSize = true, Location = new Point(32, 58), ForeColor = Color.White, Font = new Font("Segoe UI Semibold", 25F, FontStyle.Bold) };
        var description = new Label { Text = "O Chrome foi aberto na página oficial da Microsoft. Entre na sua conta e informe o código abaixo.", AutoSize = false, Size = new Size(548, 48), Location = new Point(34, 112), ForeColor = Color.FromArgb(151, 164, 182) };
        var urlLabel = new Label { Text = "1  ABRA  microsoft.com/link", AutoSize = true, Location = new Point(34, 174), ForeColor = Color.FromArgb(69, 205, 125), Font = new Font("Segoe UI Semibold", 10F, FontStyle.Bold) };
        var codeBox = new TextBox { Text = code, ReadOnly = true, TextAlign = HorizontalAlignment.Center, Font = new Font("Segoe UI Black", 31F, FontStyle.Bold), Location = new Point(32, 204), Size = new Size(552, 64), BackColor = Color.FromArgb(21, 27, 37), ForeColor = Color.White, BorderStyle = BorderStyle.FixedSingle };
        var step = new Label { Text = "2  DIGITE O CÓDIGO NO CELULAR OU NO NAVEGADOR", AutoSize = true, Location = new Point(34, 280), ForeColor = Color.FromArgb(190, 201, 215), Font = new Font("Segoe UI Semibold", 8.5F, FontStyle.Bold) };
        var copy = new Button { Text = "COPIAR CÓDIGO", Location = new Point(32, 322), Size = new Size(190, 42), FlatStyle = FlatStyle.Flat, BackColor = Color.FromArgb(27, 35, 47), ForeColor = Color.White, Cursor = Cursors.Hand };
        copy.FlatAppearance.BorderSize = 0; copy.Click += (_, _) => { Clipboard.SetText(code); copy.Text = "CÓDIGO COPIADO"; };
        var open = new Button { Text = "ABRIR NO CHROME", Location = new Point(238, 322), Size = new Size(346, 42), FlatStyle = FlatStyle.Flat, BackColor = Color.FromArgb(16, 124, 64), ForeColor = Color.White, Cursor = Cursors.Hand };
        open.FlatAppearance.BorderSize = 0; open.Click += (_, _) => OpenAgain();
        Controls.AddRange([brand, heading, description, urlLabel, codeBox, step, copy, open]);
        AcceptButton = open;
    }
    private void OpenAgain()
    {
        try
        {
            var path = new[]
            {
                Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.ProgramFiles), "Google", "Chrome", "Application", "chrome.exe"),
                Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.ProgramFilesX86), "Google", "Chrome", "Application", "chrome.exe"),
                Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), "Google", "Chrome", "Application", "chrome.exe")
            }.FirstOrDefault(File.Exists);
            if (path is not null) Process.Start(new ProcessStartInfo(path, "--new-window \"" + _url + "\"") { UseShellExecute = false });
            else Process.Start(new ProcessStartInfo("chrome.exe", "--new-window \"" + _url + "\"") { UseShellExecute = true });
        }
        catch { MessageBox.Show("Não foi possível abrir o Chrome. Acesse: " + _url, "DARKZ"); }
    }
}
