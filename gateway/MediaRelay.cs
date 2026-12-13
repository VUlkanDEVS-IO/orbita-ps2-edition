using System.Buffers.Binary;
using System.Net;
using System.Net.Sockets;

namespace DARKZserver;

/* Transport only: no xCloud session, WebRTC decoder or local game execution. */
internal sealed class MediaRelay : IAsyncDisposable
{
    private readonly UdpClient _udp = new(new IPEndPoint(IPAddress.Any, 37921));
    private readonly SemaphoreSlim _gate = new(1, 1);
    private long _sequence;
    public async Task SendMpeg2PacketAsync(IPEndPoint ps2, ReadOnlyMemory<byte> payload, uint pts90Khz, CancellationToken ct)
    {
        if (payload.Length is < 1 or > 1100) throw new ArgumentOutOfRangeException(nameof(payload));
        var packet = new byte[12 + payload.Length];
        packet[0]=(byte)'D'; packet[1]=(byte)'Z'; packet[2]=1; packet[3]=1;
        BinaryPrimitives.WriteUInt32BigEndian(packet.AsSpan(4,4), unchecked((uint)Interlocked.Increment(ref _sequence)));
        BinaryPrimitives.WriteUInt32BigEndian(packet.AsSpan(8,4), pts90Khz);
        payload.Span.CopyTo(packet.AsSpan(12));
        await _gate.WaitAsync(ct);
        try { await _udp.SendAsync(packet, ps2, ct); } finally { _gate.Release(); }
    }
    public ValueTask DisposeAsync() { _udp.Dispose(); _gate.Dispose(); return ValueTask.CompletedTask; }
}
