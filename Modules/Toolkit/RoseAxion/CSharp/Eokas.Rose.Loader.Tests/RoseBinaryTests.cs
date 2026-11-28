using System.IO;
using Xunit;

namespace Eokas
{
    public class RoseBinaryTests
    {
        [Fact]
        public void Load_primitive_roots()
        {
            var bytes = RoseBinaryTestWriter.WriteMinimalPrimitivesWithRoots();
            var lib = new RoseLibrary("demo");
            using var ms = new MemoryStream(bytes);
            Assert.True(lib.Load(new RoseBinaryStream(ms)));

            Assert.True(lib.Get("answer", out int answer));
            Assert.Equal(42, answer);
            Assert.True(lib.Get("pi", out double pi));
            Assert.Equal(3.14159, pi, 5);
            Assert.True(lib.Get("ok", out bool ok));
            Assert.True(ok);
            Assert.True(lib.Get("label", out string label));
            Assert.Equal("eokas", label);
        }

        [Fact]
        public void Reject_second_binary_load_without_clear()
        {
            var bytes = RoseBinaryTestWriter.WriteMinimalPrimitivesWithRoots();
            var lib = new RoseLibrary("once");
            using (var ms = new MemoryStream(bytes))
                Assert.True(lib.Load(new RoseBinaryStream(ms)));
            using (var ms2 = new MemoryStream(bytes))
                Assert.False(lib.Load(new RoseBinaryStream(ms2)));
        }

        [Fact]
        public void Source_to_binary_via_roset_file_ext()
        {
            const string sample =
                "rose 1 demo\n---\nschema Int: Int\n---\nvalue answer: Int = 7\n";
            var path = Path.Combine(Path.GetTempPath(), "eokas-csharp-test.roset");
            File.WriteAllText(path, sample);
            try
            {
                var lib = new RoseLibrary("x");
                Assert.True(lib.Load(path));
                Assert.True(lib.Get("answer", out int v));
                Assert.Equal(7, v);
            }
            finally
            {
                if (File.Exists(path))
                    File.Delete(path);
            }
        }
    }
}