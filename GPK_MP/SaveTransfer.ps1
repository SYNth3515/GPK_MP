# COOP s64/s65: перенос и обновление сохранений «Корсары: ГПК» для мода GPK_MP.
# Сохранение = заголовок 48 байт + данные zlib (переменные скриптов) + блок картинки (zlib: строка описания + картинка).
# 1) В данных записано имя сегмента скриптов: у одиночной игры "seadogs.c", у мода "GPK\seadogs.c" (скрипты мода лежат в
#    PROGRAM\GPK). Тулза меняет это имя, сжимает данные заново и правит в заголовке размеры (0x20 = 48 + сжатые,
#    0x28 = несжатые, 0x2C = сжатые).
# 2) В строку описания добавляется метка "@GPKMP1" (новые сохранения мода пишут её сами): меню загрузки предупреждает о
#    сохранениях без неё (interface\save_load.c SaveOld_IsCur).
# При загрузке скрипты мода приводят сохранение к текущему формату (interface\BaseInterface.c SaveVer_Check).
# -All: без вопросов обновить все профили SAVE мода (кнопка «Обновить сохранения» в меню загрузки), -Restart: потом запустить игру.
# Совместимо с PowerShell 2.0 (Windows 7).
param([string]$SpRoot = 'D:\Games\GPK', [switch]$All, [switch]$Restart, [switch]$Spawn, [switch]$Mods)
$ErrorActionPreference = 'Stop'

$cs = @'
using System;
using System.IO;
using System.IO.Compression;
using System.Text;
public static class GpkSave
{
    public const string MarkText = "@GPKMP1";
    static uint U(byte[] d, int o) { return BitConverter.ToUInt32(d, o); }
    static void W(byte[] d, int o, uint v) { byte[] b = BitConverter.GetBytes(v); Array.Copy(b, 0, d, o, 4); }
    static byte[] Inflate(byte[] d, int off, int len)
    {
        using (MemoryStream ms = new MemoryStream(d, off + 2, len - 2))
        using (DeflateStream ds = new DeflateStream(ms, CompressionMode.Decompress))
        using (MemoryStream o = new MemoryStream())
        {
            byte[] buf = new byte[65536];
            int n;
            while ((n = ds.Read(buf, 0, buf.Length)) > 0) o.Write(buf, 0, n);
            return o.ToArray();
        }
    }
    static byte[] Deflate(byte[] u)
    {
        MemoryStream o = new MemoryStream();
        o.WriteByte(0x78); o.WriteByte(0x9C);
        using (DeflateStream ds = new DeflateStream(o, CompressionMode.Compress, true)) { ds.Write(u, 0, u.Length); }
        uint a = 1, b = 0;
        for (int i = 0; i < u.Length; i++) { a = (a + u[i]) % 65521; b = (b + a) % 65521; }
        uint ad = (b << 16) | a;
        o.WriteByte((byte)(ad >> 24)); o.WriteByte((byte)(ad >> 16)); o.WriteByte((byte)(ad >> 8)); o.WriteByte((byte)ad);
        return o.ToArray();
    }
    static int Find(byte[] h, byte[] n, int from, int to)
    {
        for (int i = from; i <= to - n.Length; i++)
        {
            int k = 0;
            while (k < n.Length && h[i + k] == n[k]) k++;
            if (k == n.Length) return i;
        }
        return -1;
    }
    static byte[] Rec(string s) { byte[] t = Encoding.ASCII.GetBytes(s); byte[] r = new byte[t.Length + 3]; r[0] = 1; r[1] = (byte)(t.Length + 1); Array.Copy(t, 0, r, 2, t.Length); return r; }
    // 0 = not a save, 1 = a save of the single player, 2 = a save of the mod
    public static int Kind(byte[] d)
    {
        if (d.Length < 0x32 || Encoding.ASCII.GetString(d, 0, 4) != "ver ") return 0;
        uint csz = U(d, 0x2C);
        if (U(d, 0x20) != csz + 0x30 || 0x30 + csz > d.Length) return 0;
        byte[] u = Inflate(d, 0x30, (int)csz);
        if (Find(u, Rec("GPK\\seadogs.c"), 0, u.Length) >= 0) return 2;
        if (Find(u, Rec("seadogs.c"), 0, u.Length) >= 0) return 1;
        return 0;
    }
    public static byte[] ToMod(byte[] d)
    {
        uint csz = U(d, 0x2C);
        uint usz = U(d, 0x28);
        byte[] u = Inflate(d, 0x30, (int)csz);
        if (u.Length != usz) throw new Exception("размер данных не совпал с заголовком");
        byte[] oldR = Rec("seadogs.c");
        byte[] newR = Rec("GPK\\seadogs.c");
        int i = Find(u, oldR, 0, u.Length);
        if (i < 0) throw new Exception("нет записи сегмента seadogs.c");
        if (Find(u, oldR, i + 1, u.Length) >= 0) throw new Exception("запись сегмента встречается дважды");
        byte[] u2 = new byte[u.Length + newR.Length - oldR.Length];
        Array.Copy(u, 0, u2, 0, i);
        Array.Copy(newR, 0, u2, i, newR.Length);
        Array.Copy(u, i + oldR.Length, u2, i + newR.Length, u.Length - i - oldR.Length);
        byte[] c = Deflate(u2);
        int tail = d.Length - 0x30 - (int)csz;
        byte[] r = new byte[0x30 + c.Length + tail];
        Array.Copy(d, 0, r, 0, 0x30);
        W(r, 0x20, (uint)(c.Length + 0x30));
        W(r, 0x28, (uint)u2.Length);
        W(r, 0x2C, (uint)c.Length);
        Array.Copy(c, 0, r, 0x30, c.Length);
        Array.Copy(d, 0x30 + (int)csz, r, 0x30 + c.Length, tail);
        return r;
    }
    // the picture block after the data: u32 n + zlib(n bytes) of [u32 len][u32 picture size][data string][picture]
    static byte[] Pic(byte[] d, out int off, out int n)
    {
        off = 0x30 + (int)U(d, 0x2C);
        n = 0;
        if (off + 4 > d.Length) return null;
        n = (int)U(d, off);
        if (n < 3 || off + 4 + n > d.Length) return null;
        byte[] t = Inflate(d, off + 4, n);
        if (t.Length < 8 || 8 + U(t, 0) > t.Length) return null;
        return t;
    }
    // 1 = the data string has the mark of the mod, 0 = not, -1 = no data string
    public static int Marked(byte[] d)
    {
        int off, n;
        byte[] t = Pic(d, out off, out n);
        if (t == null) return -1;
        int len = (int)U(t, 0);
        int i = Find(t, Encoding.ASCII.GetBytes("@GPKMP"), 8, 8 + len);
        if (i < 0) return 0;
        // header 0x24 = the unpacked size of this block (s65 first builds did not update it: Bad Save)
        if (U(d, 0x24) != (uint)t.Length) return 0;
        // the string must end with its 0 byte (s65 first build put the mark after it: the game showed Bad Save)
        if (t[8 + len - 1] != 0 || Find(t, new byte[] { 0 }, 8, i) >= 0) return 0;
        return 1;
    }
    public static byte[] Mark(byte[] d)
    {
        int off, n;
        byte[] t = Pic(d, out off, out n);
        if (t == null) throw new Exception("нет строки описания");
        int len = (int)U(t, 0);
        // the text of the string without the 0 byte and without a broken old mark
        int tl = len;
        int bad = Find(t, Encoding.ASCII.GetBytes("@GPKMP"), 8, 8 + len);
        if (bad >= 0) tl = bad - 8;
        while (tl > 0 && t[8 + tl - 1] == 0) tl--;
        byte[] m = Encoding.ASCII.GetBytes(MarkText);
        int nl = tl + m.Length + 1;
        byte[] t2 = new byte[t.Length - len + nl];
        Array.Copy(t, 0, t2, 0, 8 + tl);
        Array.Copy(m, 0, t2, 8 + tl, m.Length);
        t2[8 + tl + m.Length] = 0;
        Array.Copy(t, 8 + len, t2, 8 + nl, t.Length - 8 - len);
        W(t2, 0, (uint)nl);
        byte[] c = Deflate(t2);
        int rest = d.Length - off - 4 - n;
        byte[] r = new byte[off + 4 + c.Length + rest];
        Array.Copy(d, 0, r, 0, off);
        W(r, 0x24, (uint)t2.Length);
        W(r, off, (uint)c.Length);
        Array.Copy(c, 0, r, off + 4, c.Length);
        Array.Copy(d, off + 4 + n, r, off + 4 + c.Length, rest);
        return r;
    }
}
'@
Add-Type -TypeDefinition $cs

$MpRoot = Split-Path -Parent $MyInvocation.MyCommand.Path
# s90: started by the modloader stub of the build folder (the game ran with mods): the restart goes through the modloader
$MyPath = $MyInvocation.MyCommand.Path
$FromBuild = @(Get-PSCallStack | Where-Object { $_.ScriptName -and $_.ScriptName -ne $MyPath }).Count -gt 0
if ($Mods) { $FromBuild = $true }
# s96: -Spawn = started hidden by the game (gpk:powershell, no cmd: cmd /c start lost the folder on a PC with a cmd
# AutoRun): start this script again in its own visible window and end
if ($Spawn) {
    $a = '-NoProfile -ExecutionPolicy Bypass -File "' + $MyPath + '" -SpRoot "' + $SpRoot + '"'
    if ($All) { $a += ' -All' }
    if ($Restart) { $a += ' -Restart' }
    if ($FromBuild) { $a += ' -Mods' }
    Start-Process -FilePath 'powershell.exe' -ArgumentList $a -WorkingDirectory $MpRoot | Out-Null
    # s96: the game waits for this mark in the modloader build folder before it quits: the modloader removes the folder
    # (and the stub this was started from) as soon as the game ends
    foreach ($rd in @([Environment]::CurrentDirectory, (Join-Path $MpRoot 'Versions\_modrun'))) {
        try { if (Test-Path -LiteralPath (Join-Path $rd '.modloader_session')) { [IO.File]::WriteAllText((Join-Path $rd '.modloader_spawned'), 'ok') } } catch {}
    }
    exit 0
}
$MpSave = Join-Path $MpRoot 'SAVE'
$stamp = Get-Date -Format 'yyyyMMdd_HHmmss'
$BkRoot = Join-Path (Join-Path $MpRoot '_save_backup') $stamp

# returns 'conv' (single player -> mod), 'mark' (old save of the mod marked), 'ok' (nothing to do), 'skip' (not a save)
function Update-One([IO.FileInfo]$f, [string]$dstDir, [string]$bkDir)
{
    $b = [IO.File]::ReadAllBytes($f.FullName)
    $k = [GpkSave]::Kind($b)
    if ($k -eq 0) { return 'skip' }
    $r = $b
    if ($k -eq 1) { $r = [GpkSave]::ToMod($r) }
    if ([GpkSave]::Marked($r) -eq 0) { $r = [GpkSave]::Mark($r) }
    $dst = Join-Path $dstDir $f.Name
    $same = ($r.Length -eq $b.Length) -and ($k -eq 2) -and ([GpkSave]::Marked($b) -ne 0)
    if ($same -and $dst -eq $f.FullName) { return 'ok' }
    if (Test-Path -LiteralPath $dst)
    {
        if (!(Test-Path -LiteralPath $bkDir)) { New-Item -ItemType Directory -Force -Path $bkDir | Out-Null }
        Copy-Item -LiteralPath $dst -Destination $bkDir -Force
    }
    [IO.File]::WriteAllBytes($dst, $r)
    (Get-Item -LiteralPath $dst).LastWriteTime = $f.LastWriteTime
    if ($k -eq 1) { return 'conv' }
    return 'mark'
}

function Update-Profile([IO.DirectoryInfo]$p)
{
    $bk = Join-Path $BkRoot $p.Name
    $nc = 0; $nm = 0; $ne = 0
    foreach ($f in @(Get-ChildItem -LiteralPath $p.FullName | Where-Object { !$_.PSIsContainer }))
    {
        try
        {
            $res = Update-One $f $p.FullName $bk
            if ($res -eq 'conv') { $nc++; Write-Host ('  перенесено из одиночной игры: ' + $f.Name) }
            if ($res -eq 'mark') { $nm++ }
        }
        catch { $ne++; Write-Host ('  ошибка: ' + $f.Name + ': ' + $_.Exception.Message) -ForegroundColor Yellow }
    }
    Write-Host ('Профиль ' + $p.Name + ': из одиночной игры ' + $nc + ', обновлено ' + $nm + ', ошибок ' + $ne)
}

function Get-Profiles([string]$dir) { return @(Get-ChildItem -LiteralPath $dir | Where-Object { $_.PSIsContainer -and $_.Name -ne 'NetSaves' -and $_.Name -notlike '_transfer_backup_*' }) }

if ($All)
{
    Write-Host '=== GPK_MP: обновление сохранений ===' -ForegroundColor Cyan
    $exe = Join-Path $MpRoot 'engine.exe'
    Write-Host 'Жду закрытия игры... Если зависло на каком-то этапе нажмите Enter в этом окне'
    for ($i = 0; $i -lt 60; $i++)
    {
        $pr = @(Get-Process -Name engine -ErrorAction SilentlyContinue | Where-Object { try { $_.Path -eq $exe } catch { $true } })
        if ($pr.Count -eq 0) { break }
        # the game does not quit while its window is in the background: close it at once
        if ($i -eq 2 -or $i -eq 20) { Write-Host 'Закрываю игру' -ForegroundColor Yellow; $pr | Stop-Process -Force -ErrorAction SilentlyContinue }
        Start-Sleep -Milliseconds 500
    }
    Start-Sleep -Milliseconds 500
    try
    {
        foreach ($p in (Get-Profiles $MpSave)) { Update-Profile $p }
        if (Test-Path -LiteralPath $BkRoot) { Write-Host ('Прежние файлы: ' + $BkRoot) }
        Write-Host 'Готово.' -ForegroundColor Green
    }
    catch { Write-Host ('Ошибка: ' + $_.Exception.Message) -ForegroundColor Red; Start-Sleep -Seconds 10 }
    if ($Restart)
    {
        # s90: the game inherits GPK_MODLOADER=1 from the game that started this script, and engine.exe with it does not
        # go through the modloader: the game started without mods. With mods: GPK_ModLoader.exe --run (the same mods)
        $ml = Join-Path $MpRoot 'GPK_ModLoader.exe'
        if ($FromBuild -and (Test-Path -LiteralPath $ml))
        {
            # the old modloader takes the logs back from the build folder after the game: wait for it
            $sess = Join-Path $MpRoot 'Versions\_modrun\.modloader_session'
            for ($i = 0; $i -lt 40 -and (Test-Path -LiteralPath $sess); $i++) { Start-Sleep -Milliseconds 250 }
            Remove-Item Env:GPK_MODLOADER -ErrorAction SilentlyContinue
            Write-Host 'Запускаю игру с модами (GPK_ModLoader)'
            Start-Process -FilePath $ml -ArgumentList '--run' -WorkingDirectory $MpRoot | Out-Null
        }
        else { Start-Process -FilePath $exe -WorkingDirectory $MpRoot | Out-Null }
    }
    Start-Sleep -Seconds 3
    exit 0
}

Write-Host '=== Перенос сохранений одиночной игры в мод GPK_MP ==='
Write-Host ('Всё, что перезаписывается, копируется в ' + (Join-Path $MpRoot '_save_backup') + '.')
Write-Host ''
Write-Host '1 - перенести сохранения из папки одиночной игры'
Write-Host '2 - обновить все сохранения в SAVE мода (как кнопка «Обновить сохранения» в меню загрузки)'
$mode = Read-Host 'Выбор (Enter = 1)'

if ($mode -eq '2')
{
    foreach ($p in (Get-Profiles $MpSave)) { Update-Profile $p }
    Write-Host 'Готово.'
    exit 0
}

$in = Read-Host ('Папка одиночной игры (Enter = ' + $SpRoot + ')')
if ($in) { $SpRoot = $in.Trim().Trim('"') }
$spSave = Join-Path $SpRoot 'SAVE'
if (!(Test-Path -LiteralPath $spSave)) { Write-Host ('Нет папки ' + $spSave); exit 1 }
if ((Resolve-Path -LiteralPath $spSave).Path -eq (Resolve-Path -LiteralPath $MpSave).Path) { Write-Host 'Это папка сохранений самого мода (для неё - выбор 2).'; exit 1 }

$profiles = Get-Profiles $spSave
if ($profiles.Count -eq 0) { Write-Host 'Профилей нет.'; exit 1 }
for ($i = 0; $i -lt $profiles.Count; $i++) { Write-Host (('{0,3}' -f ($i + 1)) + '  ' + $profiles[$i].Name) }
$sel = Read-Host 'Номер профиля'
$n = 0
if (![int]::TryParse($sel, [ref]$n) -or $n -lt 1 -or $n -gt $profiles.Count) { Write-Host 'Нет такого профиля.'; exit 1 }
$prof = $profiles[$n - 1]

$saves = @(Get-ChildItem -LiteralPath $prof.FullName | Where-Object { !$_.PSIsContainer -and $_.Name -ne 'options' } | Sort-Object LastWriteTime -Descending)
if ($saves.Count -eq 0) { Write-Host 'В профиле нет сохранений.'; exit 1 }
for ($i = 0; $i -lt $saves.Count; $i++) { Write-Host (('{0,3}' -f ($i + 1)) + '  ' + $saves[$i].LastWriteTime.ToString('yyyy-MM-dd HH:mm') + '  ' + $saves[$i].Name) }
$pick = Read-Host 'Номера через запятую или * для всех'
$list = @()
if ($pick.Trim() -eq '*') { $list = $saves }
else
{
    foreach ($t in $pick.Split(',')) { $m = 0; if ([int]::TryParse($t.Trim(), [ref]$m) -and $m -ge 1 -and $m -le $saves.Count) { $list += $saves[$m - 1] } }
}
if ($list.Count -eq 0) { Write-Host 'Ничего не выбрано.'; exit 1 }

$dstDir = Join-Path $MpSave $prof.Name
$newProf = !(Test-Path -LiteralPath $dstDir)
New-Item -ItemType Directory -Force -Path $dstDir | Out-Null
$opt = Join-Path $prof.FullName 'options'
if ($newProf -and (Test-Path -LiteralPath $opt)) { Copy-Item -LiteralPath $opt -Destination $dstDir -Recurse -Force; Write-Host '  настройки профиля (options) скопированы' }
$bk = Join-Path $BkRoot $prof.Name
foreach ($f in $list)
{
    try
    {
        $res = Update-One $f $dstDir $bk
        if ($res -eq 'skip') { Write-Host ('  пропущено (не сохранение): ' + $f.Name) } else { Write-Host ('  перенесено: ' + $f.Name) }
    }
    catch { Write-Host ('  ошибка: ' + $f.Name + ': ' + $_.Exception.Message) }
}
Write-Host ('Готово: ' + $dstDir)
