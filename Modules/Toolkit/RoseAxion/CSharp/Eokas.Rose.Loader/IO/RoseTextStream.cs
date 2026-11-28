using System;
using System.IO;
using System.Text;

namespace Eokas
{
    public sealed class RoseTextStream
    {
        private readonly Stream _stream;
        private readonly bool _leaveOpen;

        public RoseTextStream(Stream stream, bool leaveOpen = false)
        {
            _stream = stream ?? throw new ArgumentNullException(nameof(stream));
            _leaveOpen = leaveOpen;
        }

        public bool ReadLine(out string line)
        {
            line = "";
            var sb = new StringBuilder();
            int b;
            while ((b = _stream.ReadByte()) >= 0)
            {
                if (b == '\n')
                    break;
                if (b == '\r')
                    continue;
                sb.Append((char)b);
            }
            if (sb.Length == 0 && b < 0)
                return false;
            line = sb.ToString();
            return true;
        }

        public string ReadAllText()
        {
            using var reader = new StreamReader(_stream, Encoding.UTF8, detectEncodingFromByteOrderMarks: true, bufferSize: 1024, leaveOpen: _leaveOpen);
            return reader.ReadToEnd();
        }
    }
}