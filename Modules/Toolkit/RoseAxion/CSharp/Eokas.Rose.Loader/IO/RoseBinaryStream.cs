using System;
using System.IO;

namespace Eokas
{
    public sealed class RoseBinaryStream
    {
        private readonly Stream _stream;
        private readonly bool _leaveOpen;

        public RoseBinaryStream(Stream stream, bool leaveOpen = false)
        {
            _stream = stream ?? throw new ArgumentNullException(nameof(stream));
            _leaveOpen = leaveOpen;
        }

        public bool IsOpen => _stream.CanRead;

        internal bool ReadUInt16(out ushort value)
        {
            value = 0;
            var buf = new byte[2];
            if (_stream.Read(buf, 0, 2) != 2)
                return false;
            value = BitConverter.ToUInt16(buf, 0);
            return true;
        }

        internal bool ReadUInt32(out uint value)
        {
            value = 0;
            var buf = new byte[4];
            if (_stream.Read(buf, 0, 4) != 4)
                return false;
            value = BitConverter.ToUInt32(buf, 0);
            return true;
        }

        internal bool ReadUInt64(out ulong value)
        {
            value = 0;
            var buf = new byte[8];
            if (_stream.Read(buf, 0, 8) != 8)
                return false;
            value = BitConverter.ToUInt64(buf, 0);
            return true;
        }

        internal bool ReadInt32(out int value)
        {
            value = 0;
            var buf = new byte[4];
            if (_stream.Read(buf, 0, 4) != 4)
                return false;
            value = BitConverter.ToInt32(buf, 0);
            return true;
        }

        internal bool ReadEnum32<T>(out T value) where T : struct, Enum
        {
            value = default;
            if (!ReadInt32(out var raw))
                return false;
            value = (T)Enum.ToObject(typeof(T), raw);
            return true;
        }

        internal bool ReadString(out string value)
        {
            value = "";
            if (!ReadUInt16(out var size))
                return false;
            if (size == 0)
                return true;
            var buf = new byte[size];
            if (_stream.Read(buf, 0, size) != size)
                return false;
            value = System.Text.Encoding.UTF8.GetString(buf, 0, size);
            return true;
        }
    }
}