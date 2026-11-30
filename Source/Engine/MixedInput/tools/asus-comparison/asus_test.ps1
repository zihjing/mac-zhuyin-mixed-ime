param(
    [string]$CasesFile,
    [string]$OutFile,
    [string]$ShotDir = '',
    [string]$ShotCases = '',
    [int]$KeyDelay = 90,
    [int]$MaxSeconds = 300
)
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing
Add-Type -TypeDefinition @'
using System;
using System.Runtime.InteropServices;
using System.Text;
using System.Threading;

[StructLayout(LayoutKind.Sequential)]
public struct TF_INPUTPROCESSORPROFILE {
    public uint dwProfileType; public ushort langid; public Guid clsid; public Guid guidProfile;
    public Guid catid; public IntPtr hklSubstitute; public uint dwCaps; public IntPtr hkl; public uint dwFlags;
}

[ComImport, Guid("71C6E74C-0F28-11D8-A82A-00065B84435C"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)]
public interface ITfInputProcessorProfileMgr {
    [PreserveSig] int ActivateProfile(uint dwProfileType, ushort langid, ref Guid clsid, ref Guid guidProfile, IntPtr hkl, uint dwFlags);
    [PreserveSig] int DeactivateProfile(uint dwProfileType, ushort langid, ref Guid clsid, ref Guid guidProfile, IntPtr hkl, uint dwFlags);
    [PreserveSig] int GetProfile(uint dwProfileType, ushort langid, ref Guid clsid, ref Guid guidProfile, IntPtr hkl, out TF_INPUTPROCESSORPROFILE pProfile);
    [PreserveSig] int EnumProfiles(ushort langid, out IntPtr ppEnum);
    [PreserveSig] int ReleaseInputProcessor(ref Guid rclsid, uint dwFlags);
    [PreserveSig] int RegisterProfile();
    [PreserveSig] int UnregisterProfile();
    [PreserveSig] int GetActiveProfile(ref Guid catid, out TF_INPUTPROCESSORPROFILE pProfile);
}

public static class AsusTest {
    [StructLayout(LayoutKind.Sequential)] struct KEYBDINPUT { public ushort wVk; public ushort wScan; public uint dwFlags; public uint time; public IntPtr dwExtraInfo; }
    [StructLayout(LayoutKind.Sequential)] struct MOUSEINPUT { public int dx; public int dy; public uint mouseData; public uint dwFlags; public uint time; public IntPtr dwExtraInfo; }
    [StructLayout(LayoutKind.Explicit)] struct InputUnion { [FieldOffset(0)] public KEYBDINPUT ki; [FieldOffset(0)] public MOUSEINPUT mi; }
    [StructLayout(LayoutKind.Sequential)] struct INPUT { public uint type; public InputUnion U; }
    [StructLayout(LayoutKind.Sequential)] public struct RECT { public int Left, Top, Right, Bottom; }

    [DllImport("user32.dll", SetLastError = true)] static extern uint SendInput(uint n, INPUT[] inputs, int size);
    [DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow();
    [DllImport("user32.dll")] static extern bool SetForegroundWindow(IntPtr h);
    [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr h, out uint pid);
    [DllImport("kernel32.dll")] static extern uint GetCurrentThreadId();
    [DllImport("user32.dll")] static extern bool AttachThreadInput(uint a, uint b, bool attach);
    [DllImport("user32.dll")] static extern bool ShowWindow(IntPtr h, int cmd);
    [DllImport("user32.dll")] static extern bool BringWindowToTop(IntPtr h);
    [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern IntPtr FindWindowEx(IntPtr parent, IntPtr after, string cls, string title);
    [DllImport("user32.dll", CharSet = CharSet.Unicode, EntryPoint = "SendMessageW")] static extern IntPtr SendMessageSB(IntPtr h, uint msg, IntPtr w, StringBuilder l);
    [DllImport("user32.dll", CharSet = CharSet.Unicode, EntryPoint = "SendMessageW")] static extern IntPtr SendMessageStr(IntPtr h, uint msg, IntPtr w, string l);
    [DllImport("user32.dll", EntryPoint = "SendMessageW")] static extern IntPtr SendMessagePtr(IntPtr h, uint msg, IntPtr w, IntPtr l);
    [DllImport("user32.dll", CharSet = CharSet.Unicode, EntryPoint = "VkKeyScanW")] static extern short VkKeyScan(char c);
    [DllImport("user32.dll")] static extern uint MapVirtualKey(uint code, uint type);
    [DllImport("user32.dll")] static extern short GetKeyState(int vk);
    [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr h, out RECT r);
    [DllImport("user32.dll")] public static extern bool SetProcessDPIAware();

    static Guid CatKeyboard = new Guid("34745C63-B2F0-4784-8B67-5E12C8701A31");
    static ITfInputProcessorProfileMgr mgr;

    static ITfInputProcessorProfileMgr Mgr() {
        if (mgr == null) {
            Type t = Type.GetTypeFromCLSID(new Guid("33C53A50-F456-4884-B049-85FD643ECFED"));
            mgr = (ITfInputProcessorProfileMgr)Activator.CreateInstance(t);
        }
        return mgr;
    }

    public static string GetActiveProfile() {
        TF_INPUTPROCESSORPROFILE p;
        int hr = Mgr().GetActiveProfile(ref CatKeyboard, out p);
        return hr + "|" + p.dwProfileType + "|" + p.langid + "|" + p.clsid + "|" + p.guidProfile + "|" + p.hkl.ToInt64();
    }

    public static int Activate(uint type, ushort langid, string clsid, string profile, long hkl) {
        Guid c = new Guid(clsid); Guid g = new Guid(profile);
        return Mgr().ActivateProfile(type, langid, ref c, ref g, new IntPtr(hkl), 0x20000000u | 0x4u);
    }

    public static bool CapsLockOn() { return (GetKeyState(0x14) & 1) != 0; }

    public static bool Focus(IntPtr h) {
        uint pid;
        uint fgThread = GetWindowThreadProcessId(GetForegroundWindow(), out pid);
        uint me = GetCurrentThreadId();
        AttachThreadInput(me, fgThread, true);
        ShowWindow(h, 9);
        BringWindowToTop(h);
        SetForegroundWindow(h);
        AttachThreadInput(me, fgThread, false);
        Thread.Sleep(400);
        return GetForegroundWindow() == h;
    }

    public static bool IsOurs(uint notepadPid) {
        uint pid;
        GetWindowThreadProcessId(GetForegroundWindow(), out pid);
        return pid == notepadPid;
    }

    static void Key(ushort vk, bool up) {
        INPUT[] a = new INPUT[1];
        a[0].type = 1;
        a[0].U.ki.wVk = vk;
        a[0].U.ki.wScan = (ushort)MapVirtualKey(vk, 0);
        a[0].U.ki.dwFlags = up ? 2u : 0u;
        SendInput(1, a, Marshal.SizeOf(typeof(INPUT)));
    }

    // Returns false, without sending anything, if the foreground is not our Notepad.
    public static bool PressVk(ushort vk, uint notepadPid, int delay) {
        if (!IsOurs(notepadPid)) return false;
        Key(vk, false); Key(vk, true);
        Thread.Sleep(delay);
        return true;
    }

    public static bool TypeChar(char c, uint notepadPid, int delay) {
        if (!IsOurs(notepadPid)) return false;
        short r = VkKeyScan(c);
        if (r == -1) return false;
        ushort vk = (ushort)(r & 0xff);
        bool shift = (r & 0x100) != 0;
        if (shift) Key(0x10, false);
        Key(vk, false); Key(vk, true);
        if (shift) Key(0x10, true);
        Thread.Sleep(delay);
        return true;
    }

    static IntPtr Edit(IntPtr h) { return FindWindowEx(h, IntPtr.Zero, "Edit", null); }

    public static bool HasEdit(IntPtr h) { return Edit(h) != IntPtr.Zero; }

    public static string GetText(IntPtr h) {
        IntPtr e = Edit(h);
        int len = (int)SendMessagePtr(e, 0x0E, IntPtr.Zero, IntPtr.Zero);
        StringBuilder sb = new StringBuilder(len + 2);
        SendMessageSB(e, 0x0D, new IntPtr(len + 1), sb);
        return sb.ToString();
    }

    public static void Clear(IntPtr h) { SendMessageStr(Edit(h), 0x0C, IntPtr.Zero, ""); }
}
'@

$asusClsid = 'D9012138-88BF-46F4-B599-E69D8BA2FED6'
$asusProfile = '2939307A-285F-47F9-B909-8089DF8A7FDD'

function Show($s) { ($s -replace "`r`n", '<NL>') -replace "`n", '<NL>' }

$sw = [Diagnostics.Stopwatch]::StartNew()
# Without this, window coordinates are scaled and a screenshot misses the window.
$null = [AsusTest]::SetProcessDPIAware()
if ([AsusTest]::CapsLockOn()) { 'ABORT: Caps Lock is on'; exit 3 }

$orig = [AsusTest]::GetActiveProfile()
"original profile: $orig"
$o = $orig -split '\|'

$cases = Get-Content $CasesFile -Encoding UTF8 | Where-Object { $_ -and -not $_.StartsWith('#') }
$shots = @{}
if ($ShotCases) { foreach ($c in ($ShotCases -split ' ')) { $shots[$c] = $true } }

$p = Start-Process notepad -PassThru
$results = New-Object System.Collections.Generic.List[string]
$status = 'ok'
try {
    $null = $p.WaitForInputIdle(5000)
    for ($i = 0; $i -lt 50 -and $p.MainWindowHandle -eq [IntPtr]::Zero; $i++) { Start-Sleep -Milliseconds 100; $p.Refresh() }
    $h = $p.MainWindowHandle
    if ($h -eq [IntPtr]::Zero) { 'ABORT: no Notepad window'; exit 4 }
    if (-not [AsusTest]::HasEdit($h)) { 'ABORT: Notepad has no Edit control'; exit 4 }
    if (-not [AsusTest]::Focus($h)) { 'ABORT: cannot bring Notepad to the foreground'; exit 4 }
    $npid = [uint32]$p.Id

    $hr = [AsusTest]::Activate(1, 0x0404, $asusClsid, $asusProfile, 0)
    "activate ASUS hr=$hr"
    Start-Sleep -Milliseconds 600
    "active profile now: " + [AsusTest]::GetActiveProfile()

    $n = 0
    foreach ($spec in $cases) {
        if ($sw.Elapsed.TotalSeconds -gt $MaxSeconds) { $status = 'TIMEOUT'; break }
        [AsusTest]::Clear($h)
        Start-Sleep -Milliseconds 80
        $ok = $true
        $i = 0
        while ($i -lt $spec.Length -and $ok) {
            if ($spec.Substring($i).StartsWith('<bs>')) { $ok = [AsusTest]::PressVk(0x08, $npid, $KeyDelay); $i += 4; continue }
            if ($spec.Substring($i).StartsWith('<enter>')) { $ok = [AsusTest]::PressVk(0x0D, $npid, $KeyDelay); $i += 7; continue }
            $ch = $spec[$i]
            if ($ch -eq '_') { $ch = [char]' ' }
            $ok = [AsusTest]::TypeChar($ch, $npid, $KeyDelay)
            $i++
        }
        if (-not $ok) { $status = "ABORTED at case '$spec': foreground lost or key not typable"; break }
        Start-Sleep -Milliseconds 250

        if ($shots.ContainsKey($spec) -and $ShotDir) {
            $r = New-Object AsusTest+RECT
            $null = [AsusTest]::GetWindowRect($h, [ref]$r)
            $w = [Math]::Min($r.Right - $r.Left, 900); $ht = [Math]::Min($r.Bottom - $r.Top, 420)
            $bmp = New-Object System.Drawing.Bitmap $w, $ht
            $g = [System.Drawing.Graphics]::FromImage($bmp)
            $g.CopyFromScreen($r.Left, $r.Top, 0, 0, $bmp.Size)
            $bmp.Save((Join-Path $ShotDir ("shot_{0:d2}.png" -f $n)), [System.Drawing.Imaging.ImageFormat]::Png)
            $g.Dispose(); $bmp.Dispose()
        }

        $before = [AsusTest]::GetText($h)
        if (-not [AsusTest]::PressVk(0x0D, $npid, 200)) { $status = "ABORTED at case '$spec' (enter)"; break }
        $after = [AsusTest]::GetText($h)
        $null = [AsusTest]::PressVk(0x0D, $npid, 120)
        $results.Add(("{0}`t{1}`t{2}`t{3}" -f $n, $spec, (Show $before), (Show $after)))
        $n++
    }
}
finally {
    try { [AsusTest]::Clear($p.MainWindowHandle) } catch {}
    try {
        if ($o[1] -eq '1') { $r = [AsusTest]::Activate(1, [uint16]$o[2], $o[3], $o[4], 0) }
        else { $r = [AsusTest]::Activate(2, [uint16]$o[2], '00000000-0000-0000-0000-000000000000', '00000000-0000-0000-0000-000000000000', [int64]$o[5]) }
        "restore hr=$r ; active: " + [AsusTest]::GetActiveProfile()
    } catch { "restore failed: $_" }
    try { Stop-Process -Id $p.Id -Force } catch {}
    [IO.File]::WriteAllLines($OutFile, $results, (New-Object Text.UTF8Encoding $false))
}
"status: $status ; cases done: $($results.Count) ; seconds: $([int]$sw.Elapsed.TotalSeconds)"
