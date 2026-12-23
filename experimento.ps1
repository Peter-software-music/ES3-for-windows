$ErrorActionPreference = "Stop"
Add-Type -AssemblyName System.Windows.Forms, System.Drawing
New-Item -ItemType Directory -Force fotos, antigo/VST3/ES3.vst3/Contents/x86_64-win, antigo/Standalone, novo/VST3/ES3.vst3/Contents/x86_64-win, novo/Standalone | Out-Null
$programa = "$env:ProgramFiles\ES3\ES3.exe"
Add-Type -TypeDefinition @'
using System; using System.Runtime.InteropServices;
public static class J { [DllImport("user32.dll")] public static extern bool SetForegroundWindow (IntPtr j); [DllImport("user32.dll")] public static extern bool ShowWindow (IntPtr j, int n);
 [DllImport("user32.dll")] public static extern bool MoveWindow (IntPtr j, int x, int y, int w, int h, bool r); }
'@
function Foto ($nome) {
    $area = [System.Windows.Forms.Screen]::PrimaryScreen.Bounds
    $foto = [System.Drawing.Bitmap]::new($area.Width, $area.Height)
    [System.Drawing.Graphics]::FromImage($foto).CopyFromScreen($area.Location, [System.Drawing.Point]::Empty, $area.Size)
    $foto.Save("$PWD\fotos\$nome.png")
}
function Rodar ($nome) {
    "figura: $(& pwsh -NoProfile -File tools/figura-do-windows.ps1 $programa)"
    $p = Start-Process $programa -PassThru
    for ($i = 0; $i -lt 40 -and $p.MainWindowHandle -eq 0; ++$i) { Start-Sleep -Milliseconds 250; $p.Refresh() }
    [J]::MoveWindow($p.MainWindowHandle, 0, 0, 700, 600, $true) | Out-Null
    Start-Sleep -Seconds 3
    Foto "tela-$nome-barra"
    $t = Start-Process taskmgr -PassThru
    Start-Sleep -Seconds 5
    $j = @(Get-Process Taskmgr -ErrorAction SilentlyContinue | Where-Object MainWindowHandle -ne 0)[0]
    if ($j) { [J]::MoveWindow($j.MainWindowHandle, 200, 0, 820, 700, $true) | Out-Null; [J]::SetForegroundWindow($j.MainWindowHandle) | Out-Null }
    Start-Sleep -Seconds 3
    Foto "tela-$nome-gerenciador"
    Get-Process Taskmgr -ErrorAction SilentlyContinue | Stop-Process -Force
    $p.Kill(); $p.WaitForExit()
    Start-Sleep -Seconds 1
}
function Instalar ($arquivo) { $p = Start-Process $arquivo -ArgumentList "/VERYSILENT", "/SUPPRESSMSGBOXES", "/NORESTART" -PassThru -Wait; "instalador: $($p.ExitCode)" }

# um ES3 "antigo": uma janela qualquer, com um quadrado vermelho como figura
$q = [System.Drawing.Bitmap]::new(256, 256); $g = [System.Drawing.Graphics]::FromImage($q); $g.Clear([System.Drawing.Color]::Red); $g.Dispose()
$png = [IO.MemoryStream]::new(); $q.Save($png, [System.Drawing.Imaging.ImageFormat]::Png)
$ico = [IO.BinaryWriter]::new([IO.File]::Create("$PWD\velho.ico"))
$ico.Write([uint16] 0); $ico.Write([uint16] 1); $ico.Write([uint16] 1); $ico.Write([byte[]] (0, 0, 0, 0)); $ico.Write([uint16] 1); $ico.Write([uint16] 32); $ico.Write([uint32] $png.Length); $ico.Write([uint32] 22); $ico.Write($png.ToArray()); $ico.Close()
Set-Content velho.cs 'using System.Windows.Forms; [assembly: System.Reflection.AssemblyTitle("ES3")] [assembly: System.Reflection.AssemblyProduct("ES3")] class P { [System.STAThread] static void Main() { var f = new Form { Text = "ES3" }; f.Icon = System.Drawing.Icon.ExtractAssociatedIcon(Application.ExecutablePath); Application.Run(f); } }'
& "$env:windir\Microsoft.NET\Framework64\v4.0.30319\csc.exe" /nologo /target:winexe /win32icon:velho.ico /r:System.Windows.Forms.dll /r:System.Drawing.dll /out:antigo\Standalone\ES3.exe velho.cs
Set-Content antigo/VST3/ES3.vst3/Contents/x86_64-win/ES3.vst3 "velho"
git fetch -q --depth 1 origin c8a19540fbb3dc6e07e320be1728e521a704776f
cmd /c "git show c8a19540fbb3dc6e07e320be1728e521a704776f:installer/ES3.iss > installer\anterior.iss"
Get-CimInstance Win32_OperatingSystem | Format-List Caption, Version | Out-Host
Get-Process explorer -ErrorAction SilentlyContinue | Format-Table Id, SessionId | Out-Host
$iscc = @("${env:ProgramFiles(x86)}\Inno Setup 6\ISCC.exe", "$env:ProgramFiles\Inno Setup 6\ISCC.exe") | Where-Object { Test-Path $_ } | Select-Object -First 1
"compilador: $iscc $((Get-Item $iscc -ErrorAction SilentlyContinue).VersionInfo.ProductVersion)"
& $iscc /Qp /DVersao=1.0.0 "/DOrigem=$PWD\antigo" "/O$PWD\antigo" installer\anterior.iss

$base = "https://github.com/Peter-software-music/software-de-m-sica-pta/releases/download/v1.5.0"
Invoke-WebRequest "$base/ES3-1.5.0-Portatil.zip" -OutFile p.zip; Expand-Archive p.zip x
Copy-Item x/ES3.exe novo/Standalone; Copy-Item x/ES3.vst3 novo/VST3/ES3.vst3/Contents/x86_64-win
Invoke-WebRequest "$base/ES3-1.5.0-Instalador.exe" -OutFile i150.exe
./tools/empacotar.ps1 -Origem novo -Saida dist


function Barra ($nome) { Start-Sleep -Seconds 2; Foto "tela-$nome" }
"==== antigo"; Instalar (Get-Item antigo/ES3-1.0.0-Instalador.exe).FullName
# fixa o ES3 na barra de tarefas pela politica de layout, o unico caminho sem o mouse
Set-Content "$env:ProgramData\layout.xml" @"
<?xml version="1.0" encoding="utf-8"?>
<LayoutModificationTemplate xmlns="http://schemas.microsoft.com/Start/2014/LayoutModification" xmlns:defaultlayout="http://schemas.microsoft.com/Start/2014/FullDefaultLayout" xmlns:start="http://schemas.microsoft.com/Start/2014/StartLayout" xmlns:taskbar="http://schemas.microsoft.com/Start/2014/TaskbarLayout" Version="1">
  <CustomTaskbarLayoutCollection PinListPlacement="Replace">
    <defaultlayout:TaskbarLayout><taskbar:TaskbarPinList>
      <taskbar:DesktopApp DesktopApplicationLinkPath="%ALLUSERSPROFILE%\Microsoft\Windows\Start Menu\Programs\ES3.lnk" />
    </taskbar:TaskbarPinList></defaultlayout:TaskbarLayout>
  </CustomTaskbarLayoutCollection>
</LayoutModificationTemplate>
"@
foreach ($raiz in "HKLM:", "HKCU:") {
    New-Item "$raiz\Software\Policies\Microsoft\Windows\Explorer" -Force | Out-Null
    Set-ItemProperty "$raiz\Software\Policies\Microsoft\Windows\Explorer" LockedStartLayout 1 -Type DWord
    Set-ItemProperty "$raiz\Software\Policies\Microsoft\Windows\Explorer" StartLayoutFile "$env:ProgramData\layout.xml" -Type ExpandString
}
function Explorador { Stop-Process -Name explorer -Force -ErrorAction SilentlyContinue; Start-Sleep -Seconds 5; if (-not (Get-Process explorer -ErrorAction SilentlyContinue)) { Start-Process explorer }; Start-Sleep -Seconds 8 }
Explorador
function Fixados { Get-ChildItem "$env:APPDATA\Microsoft\Internet Explorer\Quick Launch\User Pinned" -Recurse -Filter *.lnk -ErrorAction SilentlyContinue | ForEach-Object { $l = (New-Object -ComObject WScript.Shell).CreateShortcut($_.FullName); "fixado: $($_.FullName) -> $($l.TargetPath) icone [$($l.IconLocation)] $($_.LastWriteTime)" } }
Fixados
Barra "1-fixado"
Rodar "1-antigo"
"==== 1.5.0 por cima"; Instalar (Get-Item i150.exe).FullName; Fixados; Barra "2-150-fixado"; Rodar "2-150"
"==== 1.5.3 por cima"; Instalar (Get-Item dist/ES3-1.5.3-Instalador.exe).FullName; Fixados; Barra "3-153-fixado"; Rodar "3-153"
"==== os avisos do proprio programa"
Add-Type -Namespace Avisos -Name Shell -MemberDefinition @'
[DllImport ("shell32.dll", CharSet = CharSet.Unicode)] public static extern void SHChangeNotify (int evento, uint opcoes, string arquivo, IntPtr nada);
[DllImport ("shell32.dll", CharSet = CharSet.Unicode)] public static extern void SHUpdateImage (string arquivo, int indice, uint opcoes, int figura);
[StructLayout (LayoutKind.Sequential, CharSet = CharSet.Unicode)] public struct Dados { public IntPtr Icone; public int Indice; public uint Atributos;
  [MarshalAs (UnmanagedType.ByValTStr, SizeConst = 260)] public string Nome; [MarshalAs (UnmanagedType.ByValTStr, SizeConst = 80)] public string Tipo; }
[DllImport ("shell32.dll", CharSet = CharSet.Unicode)] public static extern IntPtr SHGetFileInfo (string arquivo, uint atributos, ref Dados d, uint tamanho, uint opcoes);
'@
$d = [Avisos.Shell+Dados]::new(); $null = [Avisos.Shell]::SHGetFileInfo($programa, 0, [ref] $d, [Runtime.InteropServices.Marshal]::SizeOf($d), 0x4000)
[Avisos.Shell]::SHUpdateImage($programa, 0, 0, $d.Indice); [Avisos.Shell]::SHChangeNotify(0x2000, 0x1005, $programa, [IntPtr]::Zero); [Avisos.Shell]::SHChangeNotify(0x08000000, 0x1000, $null, [IntPtr]::Zero)
Barra "4-avisos-fixado"
Explorador
Barra "5-explorador-fixado"
