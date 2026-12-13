using System.Buffers;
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
    private readonly Label _state = new();
    private readonly Label _ip = new();
    private readonly TextBox _log = new();
    private CancellationTokenSource? _stop;
    private TcpListener? _tcp;
    private UdpClient? _udp;
    private int _clients;

    public ServerForm()
    {
        Text = "DARKZserver";
        MinimumSize = new Size(620, 430);
        Size = new Size(760, 520);
        StartPosition = FormStartPosition.CenterScreen;
        BackColor = Color.FromArgb(14, 18, 27);
        ForeColor = Color.White;
        Font = new Font("Segoe UI", 10F);

        var brand = new Label {
            Text = "DARKZserver",
            Font = new Font("Segoe UI Semibold", 25F, FontStyle.Bold),
            ForeColor = Color.FromArgb(90, 220, 150),
            AutoSize = true,
            Location = new Point(28, 22)
        };
        var subtitle = new Label {
            Text = "PS2 LAN BRIDGE  •  OPL / DARKZ ELF",
            ForeColor = Color.FromArgb(155, 170, 190),
            AutoSize = true,
            Location = new Point(32, 68)
        };
        _state.SetBounds(32, 116, 680, 30);
        _state.Font = new Font("Segoe UI Semibold", 12F, FontStyle.Bold);
        _state.Text = "●  SERVIDOR DESLIGADO";
        _state.ForeColor = Color.Silver;

        _ip.SetBounds(32, 154, 680, 42);
        _ip.Text = "Endereço LAN: —";
        _ip.ForeColor = Color.Gainsboro;

        _toggle.SetBounds(32, 214, 300, 58);
        _toggle.Text = "LIGAR SERVIDOR LAN";
        _toggle.FlatStyle = FlatStyle.Flat;
        _toggle.FlatAppearance.BorderSize = 0;
        _toggle.BackColor = Color.FromArgb(16, 124, 64);
        _toggle.ForeColor = Color.White;
        _toggle.Font = new Font("Segoe UI Semibold", 12F, FontStyle.Bold);
        _toggle.Cursor = Cursors.Hand;
        _toggle.Click += ToggleClicked;

        var info = new Label {
            Text = "O PC faz a ponte de rede. Os jogos continuam sendo executados no PS2/serviço remoto — nunca neste aplicativo.",
            ForeColor = Color.FromArgb(170, 184, 202),
            AutoSize = false,
            Location = new Point(32, 290),
            Size = new Size(680, 42)
        };
        var logTitle = new Label {
            Text = "ATIVIDADE",
            ForeColor = Color.FromArgb(90, 220, 150),
            AutoSize = true,
            Location = new Point(32, 346)
        };
        _log.SetBounds(32, 372, 680, 90);
        _log.Multiline = true;
        _log.ReadOnly = true;
        _log.ScrollBars = ScrollBars.Vertical;
        _log.BackColor = Color.FromArgb(8, 12, 19);
        _log.ForeColor = Color.FromArgb(205, 218, 232);
        _log.BorderStyle = BorderStyle.FixedSingle;

        Controls.AddRange([brand, subtitle, _state, _ip, _toggle, info, logTitle, _log]);
        FormClosing += async (_, _) => await StopServerAsync();
        RefreshAddress();
    }

    private async void ToggleClicked(object? sender, EventArgs e)
    {
        _toggle.Enabled = false;
        try
        {
            if (_stop is null) await StartServerAsync();
            else await StopServerAsync();
        }
        catch (Exception ex)
        {
            Log("Erro: " + ex.Message);
            await StopServerAsync();
        }
        finally { _toggle.Enabled = true; }
    }

    private Task StartServerAsync()
    {
        _stop = new CancellationTokenSource();
        var token = _stop.Token;
        _tcp = new TcpListener(IPAddress.Any, TcpPort);
        _tcp.Start(16);
        _udp = new UdpClient(new IPEndPoint(IPAddress.Any, DiscoveryPort));
        _toggle.Text = "PARAR SERVIDOR";
        _toggle.BackColor = Color.FromArgb(145, 48, 54);
        _state.Text = "●  SERVIDOR LAN ATIVO";
        _state.ForeColor = Color.FromArgb(90, 220, 150);
        RefreshAddress();
        Log($"Servidor ativo. UDP {DiscoveryPort} / TCP {TcpPort}.");
        _ = AcceptLoopAsync(_tcp, token);
        _ = DiscoveryLoopAsync(_udp, token);
        return Task.CompletedTask;
    }

    private async Task StopServerAsync()
    {
        var cts = _stop;
        if (cts is null) return;
        _stop = null;
        cts.Cancel();
        _tcp?.Stop();
        _udp?.Close();
        _tcp = null;
        _udp = null;
        cts.Dispose();
        _toggle.Text = "LIGAR SERVIDOR LAN";
        _toggle.BackColor = Color.FromArgb(16, 124, 64);
        _state.Text = "●  SERVIDOR DESLIGADO";
        _state.ForeColor = Color.Silver;
        _ip.Text = "Endereço LAN: —";
        Log("Servidor parado.");
        await Task.CompletedTask;
    }

    private async Task AcceptLoopAsync(TcpListener listener, CancellationToken ct)
    {
        try
        {
            while (!ct.IsCancellationRequested)
            {
                var client = await listener.AcceptTcpClientAsync(ct);
                client.NoDelay = true;
                Interlocked.Increment(ref _clients);
                Ui(() => Log("Cliente PS2/rede conectado."));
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
                    var bytes = Encoding.UTF8.GetBytes(response + "\n");
                    await stream.WriteAsync(bytes, ct);
                }
            }
            catch (OperationCanceledException) { }
            catch (IOException) { }
            catch (Exception ex) { Ui(() => Log("Cliente: " + ex.Message)); }
            finally
            {
                Interlocked.Decrement(ref _clients);
                Ui(() => Log("Cliente desconectado."));
            }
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
                if (rented[count] == (byte)'\n')
                    return Encoding.UTF8.GetString(rented, 0, count).TrimEnd('\r');
                count++;
            }
            throw new InvalidDataException("Mensagem excedeu o limite de 8 KB.");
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
                "GET_STATUS" => JsonSerializer.Serialize(new { type = "STATUS", bridge = "ready", xbox = "not_connected", catalog = "not_implemented", clients = Volatile.Read(ref _clients) }),
                _ => JsonSerializer.Serialize(new { type = "NOT_IMPLEMENTED", message = "Operacao ainda nao implementada nesta versao." })
            };
        }
        catch (JsonException)
        {
            return JsonSerializer.Serialize(new { type = "ERROR", message = "JSON invalido." });
        }
    }

    private async Task DiscoveryLoopAsync(UdpClient udp, CancellationToken ct)
    {
        try
        {
            while (!ct.IsCancellationRequested)
            {
                var packet = await udp.ReceiveAsync(ct);
                var request = Encoding.ASCII.GetString(packet.Buffer).Trim();
                if (request != "DARKZ_DISCOVER_V1") continue;
                var localIp = GetLanAddress();
                var reply = Encoding.ASCII.GetBytes($"DARKZ_SERVER_V1|{localIp}|{TcpPort}");
                await udp.SendAsync(reply, packet.RemoteEndPoint, ct);
                Ui(() => Log($"Descoberta respondida para {packet.RemoteEndPoint.Address}."));
            }
        }
        catch (OperationCanceledException) { }
        catch (ObjectDisposedException) { }
        catch (SocketException) when (ct.IsCancellationRequested) { }
        catch (Exception ex) { Ui(() => Log("UDP: " + ex.Message)); }
    }

    private void RefreshAddress()
    {
        var address = GetLanAddress();
        _ip.Text = $"Endereço LAN: {address}    |    TCP {TcpPort}    |    UDP {DiscoveryPort}";
    }

    private static string GetLanAddress()
    {
        foreach (var nic in NetworkInterface.GetAllNetworkInterfaces())
        {
            if (nic.OperationalStatus != OperationalStatus.Up ||
                nic.NetworkInterfaceType == NetworkInterfaceType.Loopback) continue;
            var ip = nic.GetIPProperties().UnicastAddresses
                .FirstOrDefault(x => x.Address.AddressFamily == AddressFamily.InterNetwork &&
                                     !IPAddress.IsLoopback(x.Address));
            if (ip is not null) return ip.Address.ToString();
        }
        return "IP não encontrado";
    }

    private void Log(string message)
    {
        if (IsDisposed) return;
        _log.AppendText($"[{DateTime.Now:HH:mm:ss}] {message}{Environment.NewLine}");
    }

    private void Ui(Action action)
    {
        if (!IsDisposed && IsHandleCreated)
            BeginInvoke(action);
    }
}
