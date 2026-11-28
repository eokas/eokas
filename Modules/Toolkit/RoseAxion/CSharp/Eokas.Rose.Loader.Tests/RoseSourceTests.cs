using Xunit;

namespace Eokas
{
    public class RoseSourceTests
    {
        private const string Sample =
            "rose 1 demo\n" +
            "---\n" +
            "schema Int: Int\n" +
            "schema String: String\n" +
            "schema Status: Options { open: #ffffffff, closed: #00000000 }\n" +
            "schema Task: Struct { title: String, state: Status }\n" +
            "---\n" +
            "value Task_1: Task = { title: \"hi\", state: open }\n";

        [Fact]
        public void Parse_sample_task()
        {
            var lib = new RoseLibrary("demo");
            var parser = new RoseSourceParser();
            Assert.True(parser.Parse(lib, Sample));
            Assert.NotNull(lib.Get("Task_1"));
            Assert.True(lib.Get(lib.Get("Task_1"), "title", out string title));
            Assert.Equal("hi", title);
            Assert.True(lib.Get(lib.Get("Task_1"), "state", out string state));
            Assert.Equal("open", state);
        }

        [Fact]
        public void Load_via_text_stream()
        {
            var lib = new RoseLibrary("demo");
            using var ms = new System.IO.MemoryStream(System.Text.Encoding.UTF8.GetBytes(Sample));
            Assert.True(lib.Load(new RoseTextStream(ms)));
            Assert.NotNull(lib.Get("Task_1"));
        }

        [Fact]
        public void Library_name_from_header()
        {
            var lib = new RoseLibrary("x");
            var parser = new RoseSourceParser();
            Assert.True(parser.Parse(lib, Sample));
            Assert.Equal("demo", lib.Name);
        }
    }
}