using System.Net;
using System.Net.Http.Json;
using System.Text.Json.Serialization;

namespace DARKZserver;

internal sealed class DeviceCodeInfo
{
    [JsonPropertyName("device_code")] public string DeviceCode { get; set; } = "";
    [JsonPropertyName("user_code")] public string UserCode { get; set; } = "";
    [JsonPropertyName("verification_uri")] public string VerificationUri { get; set; } = "";
    [JsonPropertyName("expires_in")] public int ExpiresIn { get; set; }
    [JsonPropertyName("interval")] public int Interval { get; set; } = 5;
    [JsonPropertyName("message")] public string Message { get; set; } = "";
}
internal sealed class TokenReply
{
    [JsonPropertyName("access_token")] public string? AccessToken { get; set; }
    [JsonPropertyName("refresh_token")] public string? RefreshToken { get; set; }
    [JsonPropertyName("expires_in")] public int ExpiresIn { get; set; }
    [JsonPropertyName("error")] public string? Error { get; set; }
    [JsonPropertyName("error_description")] public string? ErrorDescription { get; set; }
}
internal sealed class MicrosoftDeviceFlow : IDisposable
{
    private readonly HttpClient _http = new(new HttpClientHandler {
        AutomaticDecompression = DecompressionMethods.GZip | DecompressionMethods.Deflate
    }) { Timeout = TimeSpan.FromSeconds(20) };
    private string? _accessToken;
    public bool IsAuthenticated => !string.IsNullOrWhiteSpace(_accessToken);
    public string Status { get; private set; } = "Não conectado";

    public async Task<DeviceCodeInfo> BeginAsync(string clientId, CancellationToken ct)
    {
        if (string.IsNullOrWhiteSpace(clientId))
            throw new InvalidOperationException("Configure o Client ID de um aplicativo Microsoft (cliente público) antes do login.");
        var form = new FormUrlEncodedContent(new Dictionary<string,string> {
            ["client_id"] = clientId.Trim(), ["scope"] = "XboxLive.signin offline_access"
        });
        using var response = await _http.PostAsync(
            "https://login.microsoftonline.com/consumers/oauth2/v2.0/devicecode", form, ct);
        var info = await response.Content.ReadFromJsonAsync<DeviceCodeInfo>(cancellationToken:ct);
        if (!response.IsSuccessStatusCode || info is null || string.IsNullOrWhiteSpace(info.DeviceCode))
        {
            var body = await response.Content.ReadAsStringAsync(ct);
            throw new InvalidOperationException($"Microsoft Device Code recusado ({(int)response.StatusCode}): {body}");
        }
        Status = "Aguardando autorização";
        return info;
    }

    public async Task<TokenReply> PollAsync(string clientId, DeviceCodeInfo device, CancellationToken ct)
    {
        var stopAt = DateTimeOffset.UtcNow.AddSeconds(Math.Clamp(device.ExpiresIn, 30, 1800));
        var interval = TimeSpan.FromSeconds(Math.Clamp(device.Interval, 5, 15));
        while (DateTimeOffset.UtcNow < stopAt)
        {
            await Task.Delay(interval, ct);
            using var response = await _http.PostAsync(
                "https://login.microsoftonline.com/consumers/oauth2/v2.0/token",
                new FormUrlEncodedContent(new Dictionary<string,string> {
                    ["grant_type"] = "urn:ietf:params:oauth:grant-type:device_code",
                    ["client_id"] = clientId.Trim(), ["device_code"] = device.DeviceCode
                }), ct);
            var token = await response.Content.ReadFromJsonAsync<TokenReply>(cancellationToken:ct);
            if (token?.AccessToken is { Length: > 0 })
            {
                _accessToken = token.AccessToken;
                Status = "Microsoft autorizado; identidade Xbox ainda não validada";
                if (!string.IsNullOrWhiteSpace(token.RefreshToken)) TokenVault.SaveRefreshToken(token.RefreshToken);
                return token;
            }
            if (token?.Error == "authorization_pending") continue;
            if (token?.Error == "slow_down") { interval += TimeSpan.FromSeconds(5); continue; }
            if (token?.Error is "authorization_declined" or "bad_verification_code" or "expired_token")
                throw new InvalidOperationException($"Autorização Microsoft: {token.Error}");
            if (!response.IsSuccessStatusCode)
                throw new InvalidOperationException(token?.ErrorDescription ?? $"Erro HTTP {(int)response.StatusCode}");
        }
        throw new TimeoutException("O código Microsoft expirou.");
    }

    public async Task<bool> TryRefreshAsync(string clientId, CancellationToken ct)
    {
        if (string.IsNullOrWhiteSpace(clientId)) return false;
        var refresh = TokenVault.LoadRefreshToken();
        if (string.IsNullOrWhiteSpace(refresh)) return false;
        using var response = await _http.PostAsync(
            "https://login.microsoftonline.com/consumers/oauth2/v2.0/token",
            new FormUrlEncodedContent(new Dictionary<string,string> {
                ["grant_type"] = "refresh_token",
                ["client_id"] = clientId.Trim(),
                ["refresh_token"] = refresh,
                ["scope"] = "XboxLive.signin offline_access"
            }), ct);
        var token = await response.Content.ReadFromJsonAsync<TokenReply>(cancellationToken:ct);
        if (!response.IsSuccessStatusCode || token?.AccessToken is not { Length: > 0 })
        {
            if (token?.Error == "invalid_grant") TokenVault.DeleteRefreshToken();
            return false;
        }
        _accessToken = token.AccessToken;
        if (!string.IsNullOrWhiteSpace(token.RefreshToken)) TokenVault.SaveRefreshToken(token.RefreshToken);
        Status = "Sessão Microsoft renovada; vínculo Xbox ainda não validado";
        return true;
    }

    public string? GetAccessTokenForInProcessUse() => _accessToken;
    public void Dispose() => _http.Dispose();
}
internal static class TokenVault
{
    private static readonly string Folder = Path.Combine(
        Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), "DARKZserver");
    public static void SaveRefreshToken(string token)
    {
        Directory.CreateDirectory(Folder);
        var bytes = System.Security.Cryptography.ProtectedData.Protect(
            System.Text.Encoding.UTF8.GetBytes(token), null,
            System.Security.Cryptography.DataProtectionScope.CurrentUser);
        File.WriteAllBytes(Path.Combine(Folder, "refresh.dpapi"), bytes);
    }

    public static string? LoadRefreshToken()
    {
        var path = Path.Combine(Folder, "refresh.dpapi");
        if (!File.Exists(path)) return null;
        try
        {
            var bytes = File.ReadAllBytes(path);
            var clear = System.Security.Cryptography.ProtectedData.Unprotect(
                bytes, null, System.Security.Cryptography.DataProtectionScope.CurrentUser);
            return System.Text.Encoding.UTF8.GetString(clear);
        }
        catch (System.Security.Cryptography.CryptographicException) { DeleteRefreshToken(); return null; }
        catch (IOException) { return null; }
    }

    public static void DeleteRefreshToken()
    {
        try { File.Delete(Path.Combine(Folder, "refresh.dpapi")); }
        catch (IOException) { }
        catch (UnauthorizedAccessException) { }
    }
}
