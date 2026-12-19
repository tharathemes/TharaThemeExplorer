using System;
using System.IO;
using System.Reflection;
using System.Security.Cryptography;
public static class EmbeddedResourcesCheck
{
    public static void Main(string[] args)
    {
        Assembly assembly = Assembly.LoadFrom(Path.GetFullPath(args[0]));
        foreach (string arch in new string[] { "x86", "x64", "arm64" })
        {
            string filename = arch + ".dll";
            using (Stream embedded = assembly.GetManifestResourceStream("Thara.Navigation." + filename))
            using (Stream disk = File.OpenRead(Path.Combine(args[1], filename)))
            using (SHA256 sha = SHA256.Create())
            {
                if (embedded == null || !Equal(sha.ComputeHash(embedded), sha.ComputeHash(disk)))
                    throw new Exception("Embedded extension does not match " + filename);
            }
        }
        Console.WriteLine("PASS all three embedded native DLLs match the source package");
    }
    private static bool Equal(byte[] a, byte[] b)
    {
        if (a.Length != b.Length) return false;
        for (int i = 0; i < a.Length; ++i) if (a[i] != b[i]) return false;
        return true;
    }
}
