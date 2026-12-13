using System.Collections.Concurrent;
using System.Drawing;
using System.Drawing.Imaging;

namespace DARKZserver;

internal sealed record GameEntry(string Id, string Title, string? CoverUrl, bool CloudEligible, string? Subtitle = null);
internal sealed class CatalogCache
{
    private readonly string _root = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), "DARKZserver", "cache");
    private readonly ConcurrentDictionary<string,GameEntry> _games = new();
    private readonly HttpClient _http = new() { Timeout = TimeSpan.FromSeconds(8) };
    private const long MaxSourceBytes = 2 * 1024 * 1024;
    private const long MaxCacheBytes = 24 * 1024 * 1024;
    public CatalogCache() { Directory.CreateDirectory(_root); }

    public void ReplacePage(IEnumerable<GameEntry> page)
    {
        foreach (var game in page.Take(100))
            if (!string.IsNullOrWhiteSpace(game.Id) && !string.IsNullOrWhiteSpace(game.Title))
                _games[game.Id] = game;
    }
    public IReadOnlyList<GameEntry> GetPage(int offset, int limit)
    {
        offset = Math.Clamp(offset, 0, 10000); limit = Math.Clamp(limit, 1, 20);
        return _games.Values.OrderBy(x => x.Title, StringComparer.OrdinalIgnoreCase).Skip(offset).Take(limit).ToArray();
    }
    public async Task<string?> CacheCoverAsync(GameEntry game, CancellationToken ct)
    {
        if (string.IsNullOrWhiteSpace(game.CoverUrl) ||
            !Uri.TryCreate(game.CoverUrl, UriKind.Absolute, out var uri) || uri.Scheme != Uri.UriSchemeHttps) return null;
        var name = Convert.ToHexString(System.Security.Cryptography.SHA256.HashData(System.Text.Encoding.UTF8.GetBytes(game.Id)))[..24] + ".jpg";
        var path = Path.Combine(_root, name);
        if (File.Exists(path)) return path;
        using var response = await _http.GetAsync(uri, HttpCompletionOption.ResponseHeadersRead, ct);
        response.EnsureSuccessStatusCode();
        if (response.Content.Headers.ContentLength is > MaxSourceBytes) throw new InvalidDataException("Capa original excede 2 MB.");
        await using var input = await response.Content.ReadAsStreamAsync(ct);
        using var sourceBytes = new MemoryStream();
        var buffer = new byte[8192]; int read;
        while ((read = await input.ReadAsync(buffer, ct)) > 0) {
            if (sourceBytes.Length + read > MaxSourceBytes) throw new InvalidDataException("Capa original excede 2 MB.");
            sourceBytes.Write(buffer, 0, read);
        }
        sourceBytes.Position = 0;
        using var source = Image.FromStream(sourceBytes, false, true);
        var width = 128; var height = Math.Clamp((int)Math.Round(source.Height * (128.0 / source.Width)), 64, 256);
        using var bitmap = new Bitmap(width, height);
        using (var graphics = Graphics.FromImage(bitmap)) {
            graphics.InterpolationMode = System.Drawing.Drawing2D.InterpolationMode.Bilinear;
            graphics.CompositingQuality = System.Drawing.Drawing2D.CompositingQuality.HighSpeed;
            graphics.DrawImage(source, 0, 0, width, height);
        }
        var codec = ImageCodecInfo.GetImageEncoders().First(x => x.MimeType == "image/jpeg");
        using var parameters = new EncoderParameters(1);
        parameters.Param[0] = new EncoderParameter(Encoder.Quality, 68L);
        using var output = new MemoryStream(); bitmap.Save(output, codec, parameters);
        if (output.Length > 48 * 1024) throw new InvalidDataException("Capa reduzida excede 48 KB.");
        EnforceCacheLimit(); await File.WriteAllBytesAsync(path, output.ToArray(), ct); return path;
    }
    private void EnforceCacheLimit()
    {
        var files = new DirectoryInfo(_root).GetFiles("*.jpg").OrderBy(x => x.LastAccessTimeUtc).ToArray();
        long total = files.Sum(x => x.Length);
        foreach (var file in files) { if (total <= MaxCacheBytes) break; try { total -= file.Length; file.Delete(); } catch (IOException) { } }
    }
}
