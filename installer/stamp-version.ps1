param(
    [Parameter(Mandatory = $true)]
    [string]$Exe,
    [Parameter(Mandatory = $true)]
    [string]$Version
)
$ErrorActionPreference = "Stop"

if ($Version -notmatch '^\d+\.\d+\.\d+(\.\d+)?$') {
    throw "Version must be major.minor.patch or major.minor.patch.build: $Version"
}
if (-not (Test-Path -LiteralPath $Exe)) {
    throw "Executable not found: $Exe"
}
$full = (Resolve-Path -LiteralPath $Exe).Path

Add-Type -TypeDefinition @'
using System;
using System.ComponentModel;
using System.IO;
using System.Runtime.InteropServices;

public static class VeinVersionResource
{
    [DllImport("kernel32.dll", CharSet = CharSet.Unicode, SetLastError = true)]
    private static extern IntPtr BeginUpdateResourceW(string fileName, bool deleteExistingResources);

    [DllImport("kernel32.dll", SetLastError = true)]
    private static extern bool UpdateResourceW(IntPtr hUpdate, IntPtr lpType, IntPtr lpName, ushort wLanguage, byte[] lpData, uint cbData);

    [DllImport("kernel32.dll", SetLastError = true)]
    private static extern bool EndUpdateResourceW(IntPtr hUpdate, bool discard);

    private const ushort LangEnUs = 0x0409;
    private const ushort CodePageUnicode = 0x04B0;

    private static void Pad4(MemoryStream ms)
    {
        while ((ms.Length & 3) != 0) ms.WriteByte(0);
    }

    private static byte[] Utf16Z(string value)
    {
        return System.Text.Encoding.Unicode.GetBytes(value + "\0");
    }

    private static int BeginNode(MemoryStream ms, BinaryWriter w, string key, ushort valueLength, ushort type)
    {
        Pad4(ms);
        int start = (int)ms.Length;
        w.Write((ushort)0);
        w.Write(valueLength);
        w.Write(type);
        w.Write(Utf16Z(key));
        Pad4(ms);
        w.Flush();
        return start;
    }

    private static void PutUInt16(MemoryStream ms, int offset, ushort value)
    {
        long pos = ms.Position;
        ms.Position = offset;
        ms.WriteByte((byte)(value & 0xFF));
        ms.WriteByte((byte)(value >> 8));
        ms.Position = pos;
    }

    private static void EndNode(MemoryStream ms, BinaryWriter w, int start)
    {
        w.Flush();
        int length = (int)ms.Length - start;
        if (length > ushort.MaxValue) throw new InvalidOperationException("Version resource node is too large");
        PutUInt16(ms, start, (ushort)length);
    }

    private static void PushString(MemoryStream ms, BinaryWriter w, string key, string value)
    {
        int start = BeginNode(ms, w, key, 0, 1);
        w.Write(Utf16Z(value));
        w.Flush();
        EndNode(ms, w, start);
        int units = value.Length + 1;
        if (units > ushort.MaxValue) throw new InvalidOperationException("Version string is too long");
        PutUInt16(ms, start + 2, (ushort)units);
    }

    private static byte[] Build(string version, ushort major, ushort minor, ushort patch, ushort build)
    {
        using (var ms = new MemoryStream())
        using (var w = new BinaryWriter(ms))
        {
            int root = BeginNode(ms, w, "VS_VERSION_INFO", 52, 0);
            uint verMs = ((uint)major << 16) | minor;
            uint verLs = ((uint)patch << 16) | build;
            w.Write(0xFEEF04BDu);
            w.Write(0x00010000u);
            w.Write(verMs);
            w.Write(verLs);
            w.Write(verMs);
            w.Write(verLs);
            w.Write(0x0000003Fu);
            w.Write(0u);
            w.Write(0x00040004u);
            w.Write(1u);
            w.Write(0u);
            w.Write(0u);
            w.Write(0u);

            int sfi = BeginNode(ms, w, "StringFileInfo", 0, 1);
            int table = BeginNode(ms, w, "040904B0", 0, 1);
            PushString(ms, w, "FileDescription", "Vein disk map and cleanup tool");
            PushString(ms, w, "FileVersion", version);
            PushString(ms, w, "InternalName", "vein");
            PushString(ms, w, "OriginalFilename", "vein.exe");
            PushString(ms, w, "ProductName", "Vein");
            PushString(ms, w, "ProductVersion", version);
            EndNode(ms, w, table);
            EndNode(ms, w, sfi);

            int vfi = BeginNode(ms, w, "VarFileInfo", 0, 1);
            int translation = BeginNode(ms, w, "Translation", 4, 0);
            w.Write(LangEnUs);
            w.Write(CodePageUnicode);
            w.Flush();
            EndNode(ms, w, translation);
            EndNode(ms, w, vfi);
            EndNode(ms, w, root);
            w.Flush();
            return ms.ToArray();
        }
    }

    public static void Replace(string exePath, string version)
    {
        Version parsed;
        if (!Version.TryParse(version, out parsed)) throw new ArgumentException("Invalid version: " + version);
        ushort major = (ushort)parsed.Major;
        ushort minor = (ushort)parsed.Minor;
        ushort patch = parsed.Build < 0 ? (ushort)0 : (ushort)parsed.Build;
        ushort build = parsed.Revision < 0 ? (ushort)0 : (ushort)parsed.Revision;
        byte[] data = Build(version, major, minor, patch, build);

        IntPtr handle = BeginUpdateResourceW(exePath, false);
        if (handle == IntPtr.Zero) throw new Win32Exception(Marshal.GetLastWin32Error(), "BeginUpdateResource failed");
        try
        {
            if (!UpdateResourceW(handle, new IntPtr(16), new IntPtr(1), LangEnUs, data, (uint)data.Length))
                throw new Win32Exception(Marshal.GetLastWin32Error(), "UpdateResource(RT_VERSION) failed");
            IntPtr toCommit = handle;
            handle = IntPtr.Zero;
            if (!EndUpdateResourceW(toCommit, false))
                throw new Win32Exception(Marshal.GetLastWin32Error(), "EndUpdateResource failed");
        }
        finally
        {
            if (handle != IntPtr.Zero) EndUpdateResourceW(handle, true);
        }
    }
}
'@

[VeinVersionResource]::Replace($full, $Version)
$info = [System.Diagnostics.FileVersionInfo]::GetVersionInfo($full)
if ($info.FileVersion -ne $Version -or $info.ProductVersion -ne $Version) {
    throw "Version stamp verification failed: FileVersion='$($info.FileVersion)', ProductVersion='$($info.ProductVersion)', expected '$Version'"
}
Write-Output "Stamped $full version $Version"
