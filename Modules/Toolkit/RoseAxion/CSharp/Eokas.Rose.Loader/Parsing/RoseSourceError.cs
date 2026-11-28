namespace Eokas
{
    public sealed class RoseSourceError
    {
        public int Line { get; internal set; }
        public int Column { get; internal set; }
        public string Message { get; internal set; } = "";
        public string NearText { get; internal set; } = "";
    }
}