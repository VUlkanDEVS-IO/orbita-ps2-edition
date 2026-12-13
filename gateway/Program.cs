using System.Buffers;
using System.Diagnostics;
using System.Net;
using System.Net.NetworkInformation;
using System.Net.Sockets;
using System.Text;
using System.Text.Json;

namespace DARKZserver;

internal static class Program
{
    [STAThread]
    private static void Main()
    {
        ApplicationConfiguration.Initialize();
        Application.Run(new ServerForm());
    }
}

internal sealed class ServerForm : Form
{
    private const int DiscoveryPort = 37919;
    private const int TcpPort = 37920;
    private const int MaxLineBytes = 8192;

    private readonly Button _toggle = new();
    private readonly Button _login = new();
    private readonly TextBox _clientId = new();
    private readonly Label _state = new();
    private readonly Label _ip = new();
    private readonly Label _authStatus = new();
    private readonly Label _deviceCode = new();
    private readonly TextBox _log = new();
    private readonly MicrosoftDeviceFlow _identity = new();
    private readonly CatalogCache _catalog = new();
    private readonly TrackBar _volume = new() { Minimum = 0, Maximum = 100, Value = 80, TickFrequency = 10 };
    private readonly TrackBar _brightness = new() { Minimum = 20, Maximum = 100, Value = 100, TickFrequency = 10 };
    private readonly Label _volumeValue = new();
    private readonly Label _brightnessValue = new();
    private readonly Button _catalogButton = new();
    private readonly Button _sourceButton = new();
    private CancellationTokenSource? _stop;
    private CancellationTokenSource? _authStop;
    private TcpListener? _tcp;
    private UdpClient? _udp;
    private int _clients;
    private volatile int _volumeSetting = 80;
    private volatile int _brightnessSetting = 100;

    public ServerForm()
    {
        Text = "DARKZserver";
        MinimumSize = new Size(980, 700);
        Size = new Size(1120, 760);
        StartPosition = FormStartPosition.CenterScreen;
        BackColor = Color.FromArgb(14, 18, 27);
        ForeColor = Color.White;
        Font = new Font("Segoe UI", 10F);

        var brand = new Label { Text = "DARKZserver", Font = new Font("Segoe UI Semibold", 25F, FontStyle.Bold),
            ForeColor = Color.FromArgb(90, 220, 150), AutoSize = true, Location = new Point(28, 18) };
        var xboxMark = new Label { Text = "X", Font = new Font("Segoe UI Black", 24F, FontStyle.Bold),
            ForeColor = Color.White, BackColor = Color.FromArgb(16, 124, 16), TextAlign = ContentAlignment.MiddleCenter,
            Size = new Size(46, 46), Location = new Point(290, 16) };
        var subtitle = new Label { Text = "XBOX CLOUD COMPANION  •  PS2 / OPL / DARKZ ELF", ForeColor = Color.FromArgb(155, 170, 190),
            AutoSize = true, Location = new Point(32, 64) };
        _sourceButton.SetBounds(760, 58, 300, 32); _sourceButton.Text = "PS2 OPEN SOURCE / CÓDIGO";
        StyleButton(_sourceButton, Color.FromArgb(42, 58, 78));
        _sourceButton.Click += (sender, args) => Process.Start(new ProcessStartInfo("https://github.com/VUlkanDEVS-IO/orbita-ps2-edition") { UseShellExecute = true });

        _state.SetBounds(32, 100, 680, 28);
        _state.Font = new Font("Segoe UI Semibold", 12F, FontStyle.Bold);
        _state.Text = "●  SERVIDOR DESLIGADO"; _state.ForeColor = Color.Silver;
        _ip.SetBounds(32, 132, 700, 28); _ip.Text = "Endereço LAN: —"; _ip.ForeColor = Color.Gainsboro;

        _toggle.SetBounds(32, 168, 300, 52); _toggle.Text = "LIGAR SERVIDOR LAN";
        StyleButton(_toggle, Color.FromArgb(16, 124, 64));
        _toggle.Click += ToggleClicked;

        var authTitle = new Label { Text = "CONTA MICROSOFT", ForeColor = Color.FromArgb(90, 220, 150),
            AutoSize = true, Location = new Point(32, 240) };
        var clientLabel = new Label { Text = "Client ID do aplicativo Microsoft:", ForeColor = Color.Gainsboro,
            AutoSize = true, Location = new Point(32, 270) };
        _clientId.SetBounds(32, 296, 450, 30); _clientId.Text = LoadClientId(); _clientId.BackColor = Color.FromArgb(8, 12, 19);
        _clientId.ForeColor = Color.White; _clientId.BorderStyle = BorderStyle.FixedSingle;
        _login.SetBounds(494, 294, 220, 34); _login.Text = "ENTRAR COM MICROSOFT";
        StyleButton(_login, Color.FromArgb(35, 74, 128)); _login.Click += LoginClicked;
        _authStatus.SetBounds(32, 334, 690, 24); _authStatus.Text = "Não conectado";
        _authStatus.ForeColor = Color.Silver;
        _deviceCode.SetBounds(32, 360, 690, 48); _deviceCode.Text = "O código de autorização aparecerá aqui.";
        _deviceCode.ForeColor = Color.FromArgb(255, 205, 110);

        var info = new Label { Text = "O PC é somente a ponte: não emula nem executa jogos. O DARKZ ELF continua no PS2.",
            ForeColor = Color.FromArgb(170, 184, 202), AutoSize = false,
            Location = new Point(32, 414), Size = new Size(700, 32) };
        var cacheInfo = new Label { Text = "Cache de capas: 128 px • JPEG • até 48 KB por capa • limite de 24 MB",
            ForeColor = Color.FromArgb(140, 160, 180), AutoSize = true, Location = new Point(32, 448) };
        var settingsTitle = new Label { Text = "CONTROLES REMOTOS DO PS2", ForeColor = Color.FromArgb(90, 220, 150),
            AutoSize = true, Location = new Point(760, 104) };
        var volumeTitle = new Label { Text = "VOLUME DO CONSOLE", ForeColor = Color.Gainsboro,
            AutoSize = true, Location = new Point(760, 142) };
        _volume.SetBounds(756, 168, 290, 42); _volume.BackColor = BackColor;
        _volumeValue.SetBounds(1050, 174, 55, 24); _volumeValue.ForeColor = Color.White;
        var brightnessTitle = new Label { Text = "BRILHO DA INTERFACE DARKZ", ForeColor = Color.Gainsboro,
            AutoSize = true, Location = new Point(760, 228) };
        _brightness.SetBounds(756, 254, 290, 42); _brightness.BackColor = BackColor;
        _brightnessValue.SetBounds(1050, 260, 55, 24); _brightnessValue.ForeColor = Color.White;
        _volume.ValueChanged += (sender, args) => UpdateSettingLabels();
        _brightness.ValueChanged += (sender, args) => UpdateSettingLabels();
        var settingsNote = new Label { Text = "Os ajustes são enviados ao ELF pela rede; brilho afeta a imagem DARKZ, não a TV.",
            ForeColor = Color.FromArgb(140, 160, 180), AutoSize = false, Size = new Size(340, 42),
            Location = new Point(760, 300) };
        var catalogTitle = new Label { Text = "JOGOS E CATÁLOGO", ForeColor = Color.FromArgb(90, 220, 150),
            AutoSize = true, Location = new Point(760, 362) };
        _catalogButton.SetBounds(760, 394, 300, 42); _catalogButton.Text = "ABRIR CATÁLOGO XBOX";
        StyleButton(_catalogButton, Color.FromArgb(16, 124, 64));
        _catalogButton.Click += (sender, args) => Process.Start(new ProcessStartInfo("https://www.xbox.com/pt-BR/play") { UseShellExecute = true });
        var catalogNote = new Label { Text = "Catálogo oficial abre no navegador. A lista nativa no PS2 aguarda uma fonte Xbox autorizada/estável.",
            ForeColor = Color.FromArgb(140, 160, 180), AutoSize = false, Size = new Size(340, 58),
            Location = new Point(760, 444) };
        var logTitle = new Label { Text = "ATIVIDADE / CONEXÕES", ForeColor = Color.FromArgb(90, 220, 150),
            AutoSize = true, Location = new Point(32, 482) };
        _log.SetBounds(32, 508, 1020, 170); _log.Multiline = true; _log.ReadOnly = true;
        _log.ScrollBars = ScrollBars.Vertical; _log.BackColor = Color.FromArgb(8, 12, 19);
        _log.ForeColor = Color.FromArgb(205, 218, 232); _log.BorderStyle = BorderStyle.FixedSingle;

        Controls.AddRange([brand, xboxMark, subtitle, _state, _ip, _toggle, authTitle, clientLabel, _clientId,
            _login, _authStatus, _deviceCode, info, cacheInfo, _sourceButton, settingsTitle, volumeTitle, _volume, _volumeValue,
            brightnessTitle, _brightness, _brightnessValue, settingsNote, catalogTitle, _catalogButton, catalogNote,
            logTitle, _log]);
        UpdateSettingLabels();
        FormClosing += async (_, _) => { _authStop?.Cancel(); await StopServerAsync(); _identity.Dispose(); };
        RefreshAddress();
    }

    private static void StyleButton(Button button, Color color)
    {
        button.FlatStyle = FlatStyle.Flat; button.FlatAppearance.BorderSize = 0;
        button.BackColor = color; button.ForeColor = Color.White;
        button.Font = new Font("Segoe UI Semibold", 10F, FontStyle.Bold);
        button.Cursor = Cursors.Hand;
    }

    private async void ToggleClicked(object? sender, EventArgs e)
    {
        _toggle.Enabled = false;
        try { if (_stop is null) await StartServerAsync(); else await StopServerAsync(); }
        catch (Exception ex) { Log("Erro: " + ex.Message); await StopServerAsync(); }
        finally { _toggle.Enabled = true; }
    }

    private Task StartServerAsync()
    {
        _stop = new CancellationTokenSource();
        var token = _stop.Token;
        _tcp = new TcpListener(IPAddress.Any, TcpPort); _tcp.Start(16);
        _udp = new UdpClient(new IPEndPoint(IPAddress.Any, DiscoveryPort));
        _toggle.Text = "PARAR SERVIDOR"; _toggle.BackColor = Color.FromArgb(145, 48, 54);
        _state.Text = "●  SERVIDOR LAN ATIVO"; _state.ForeColor = Color.FromArgb(90, 220, 150);
        RefreshAddress(); Log($"LAN ativo. UDP {DiscoveryPort} / TCP {TcpPort}.");
        _ = AcceptLoopAsync(_tcp, token); _ = DiscoveryLoopAsync(_udp, token);
        return Task.CompletedTask;
    }

    private async Task StopServerAsync()
    {
        var cts = _stop; if (cts is null) return;
        _stop = null; cts.Cancel(); _tcp?.Stop(); _udp?.Close(); _tcp = null; _udp = null; cts.Dispose();
        _toggle.Text = "LIGAR SERVIDOR LAN"; _toggle.BackColor = Color.FromArgb(16, 124, 64);
        _state.Text = "●  SERVIDOR DESLIGADO"; _state.ForeColor = Color.Silver;
        _ip.Text = "Endereço LAN: —"; Log("Servidor parado.");
        await Task.CompletedTask;
    }

    private async void LoginClicked(object? sender, EventArgs e)
    {
        _login.Enabled = false; _authStop?.Cancel(); _authStop = new CancellationTokenSource();
        var ct = _authStop.Token;
        try
        {
            var clientId = _clientId.Text.Trim();
            SaveClientId(clientId);
            if (await _identity.TryRefreshAsync(clientId, ct))
            {
                _authStatus.Text = "Sessão Microsoft renovada. Vínculo Xbox/perfil ainda não confirmado.";
                _deviceCode.Text = "Sessão restaurada com refresh token protegido pelo DPAPI.";
                Log("Sessão Microsoft renovada com sucesso.");
                return;
            }
            var device = await _identity.BeginAsync(clientId, ct);
            _deviceCode.Text = $"CÓDIGO: {device.UserCode}    •    {device.VerificationUri}";
            _authStatus.Text = "Aguardando você autorizar no navegador…";
            Log("Código Microsoft solicitado. Nenhum token será exibido no log.");
            Process.Start(new ProcessStartInfo(device.VerificationUri) { UseShellExecute = true });
            var token = await _identity.PollAsync(clientId, device, ct);
            _authStatus.Text = "Microsoft autorizado. Vínculo Xbox/perfil ainda não confirmado.";
            _deviceCode.Text = "Autorização concluída. O token de atualização foi protegido pelo DPAPI do Windows.";
            Log($"Microsoft OAuth concluído; access token válido por aproximadamente {token.ExpiresIn}s.");
        }
        catch (OperationCanceledException) { _authStatus.Text = "Login cancelado."; }
        catch (Exception ex) { _authStatus.Text = "Falha no login: " + ex.Message; Log("OAuth: " + ex.Message); }
        finally { _login.Enabled = true; }
    }

    private async Task AcceptLoopAsync(TcpListener listener, CancellationToken ct)
    {
        try
        {
            while (!ct.IsCancellationRequested)
            {
                var client = await listener.AcceptTcpClientAsync(ct); client.NoDelay = true;
                Interlocked.Increment(ref _clients); Ui(() => Log("Cliente LAN conectado."));
                _ = HandleClientAsync(client, ct);
            }
        }
        catch (OperationCanceledException) { }
        catch (ObjectDisposedException) { }
        catch (SocketException) when (ct.IsCancellationRequested) { }
        catch (Exception ex) { Ui(() => Log("TCP: " + ex.Message)); }
    }

    private async Task HandleClientAsync(TcpClient client, CancellationToken ct)
    {
        using (client)
        {
            try
            {
                var stream = client.GetStream();
                while (!ct.IsCancellationRequested && client.Connected)
                {
                    var line = await ReadBoundedLineAsync(stream, MaxLineBytes, ct);
                    if (line is null) break;
                    var response = ProcessMessage(line);
                    await stream.WriteAsync(Encoding.UTF8.GetBytes(response + "\n"), ct);
                }
            }
            catch (OperationCanceledException) { }
            catch (IOException) { }
            catch (Exception ex) { Ui(() => Log("Cliente: " + ex.Message)); }
            finally { Interlocked.Decrement(ref _clients); Ui(() => Log("Cliente desconectado.")); }
        }
    }

    private static async Task<string?> ReadBoundedLineAsync(NetworkStream stream, int limit, CancellationToken ct)
    {
        var rented = ArrayPool<byte>.Shared.Rent(limit);
        try
        {
            var count = 0;
            while (count < limit)
            {
                var read = await stream.ReadAsync(rented.AsMemory(count, 1), ct);
                if (read == 0) return count == 0 ? null : Encoding.UTF8.GetString(rented, 0, count);
                if (rented[count] == (byte)'\n') return Encoding.UTF8.GetString(rented, 0, count).TrimEnd('\r');
                count++;
            }
            throw new InvalidDataException("Mensagem excedeu 8 KB.");
        }
        finally { ArrayPool<byte>.Shared.Return(rented); }
    }

    private string ProcessMessage(string line)
    {
        try
        {
            using var doc = JsonDocument.Parse(line);
            var root = doc.RootElement;
            var type = root.TryGetProperty("type", out var t) ? t.GetString() : null;
            return type switch
            {
                "HELLO" => JsonSerializer.Serialize(new { type = "HELLO_ACK", protocol = 1, server = "DARKZserver" }),
                "PING" => JsonSerializer.Serialize(new { type = "PONG", nonce = root.TryGetProperty("nonce", out var n) ? n.ToString() : "" }),
                "GET_STATUS" => JsonSerializer.Serialize(new {
                    type = "STATUS", bridge = "ready", microsoft = _identity.IsAuthenticated ? "oauth_authorized" : "not_connected",
                    xbox_profile = "not_implemented", catalog = "provider_not_connected", clients = Volatile.Read(ref _clients)
                }),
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
        var offset = root.TryGetProperty("offset", out var o) && o.TryGetInt32(out var ov) ? ov : 0;
        var limit = root.TryGetProperty("limit", out var l) && l.TryGetInt32(out var lv) ? lv : 12;
        var games = _catalog.GetPage(offset, limit);
        return JsonSerializer.Serialize(new {
            type = "CATALOG_PAGE", offset, limit = Math.Clamp(limit, 1, 20), count = games.Count,
            source = "provider_not_connected", games,
            message = "A camada de cache está pronta; uma fonte Xbox autorizada/estável ainda precisa ser integrada."
        });
    }

    private async Task DiscoveryLoopAsync(UdpClient udp, CancellationToken ct)
    {
        try
        {
            while (!ct.IsCancellationRequested)
            {
                var packet = await udp.ReceiveAsync(ct);
                if (Encoding.ASCII.GetString(packet.Buffer).Trim() != "DARKZ_DISCOVER_V1") continue;
                var reply = Encoding.ASCII.GetBytes($"DARKZ_SERVER_V1|{GetLanAddress()}|{TcpPort}");
                await udp.SendAsync(reply, packet.RemoteEndPoint, ct);
                Ui(() => Log($"Descoberta respondida para {packet.RemoteEndPoint.Address}."));
            }
        }
        catch (OperationCanceledException) { }
        catch (ObjectDisposedException) { }
        catch (SocketException) when (ct.IsCancellationRequested) { }
        catch (Exception ex) { Ui(() => Log("UDP: " + ex.Message)); }
    }


    private static string ClientSettingsPath => Path.Combine(
        Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), "DARKZserver", "client-id.txt");

    private static string LoadClientId()
    {
        try { return File.Exists(ClientSettingsPath) ? File.ReadAllText(ClientSettingsPath).Trim() : ""; }
        catch (IOException) { return ""; }
    }

    private static void SaveClientId(string value)
    {
        if (string.IsNullOrWhiteSpace(value)) return;
        Directory.CreateDirectory(Path.GetDirectoryName(ClientSettingsPath)!);
        File.WriteAllText(ClientSettingsPath, value.Trim());
    }

    private void RefreshAddress() => _ip.Text = $"Endereço LAN: {GetLanAddress()}    |    TCP {TcpPort}    |    UDP {DiscoveryPort}";

    private static string GetLanAddress()
    {
        foreach (var nic in NetworkInterface.GetAllNetworkInterfaces())
        {
            if (nic.OperationalStatus != OperationalStatus.Up || nic.NetworkInterfaceType == NetworkInterfaceType.Loopback) continue;
            var ip = nic.GetIPProperties().UnicastAddresses.FirstOrDefault(x =>
                x.Address.AddressFamily == AddressFamily.InterNetwork && !IPAddress.IsLoopback(x.Address));
            if (ip is not null) return ip.Address.ToString();
        }
        return "IP não encontrado";
    }

    private void UpdateSettingLabels()
    {
        _volumeSetting = _volume.Value;
        _brightnessSetting = _brightness.Value;
        _volumeValue.Text = $"{_volumeSetting}%";
        _brightnessValue.Text = $"{_brightnessSetting}%";
    }

    private void Log(string message)
    {
        if (!IsDisposed) _log.AppendText($"[{DateTime.Now:HH:mm:ss}] {message}{Environment.NewLine}");
    }
    private void Ui(Action action) { if (!IsDisposed && IsHandleCreated) BeginInvoke(action); }
}
