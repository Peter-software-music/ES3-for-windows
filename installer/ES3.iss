; Instalador do ES3 para Windows 10 e 11 de 64 bits. Feito com o Inno Setup 6.
;
;   ISCC /DVersao=1.0.0 /DOrigem=..\build\ES3_artefacts\Release /O..\dist installer\ES3.iss
;
; Por que pede permissao de administrador: o FL Studio so procura plugins VST3 na pasta do sistema
; (C:\Program Files\Common Files\VST3), e gravar nela exige essa permissao.

#ifndef Versao
  #define Versao "1.0.0"
#endif
#ifndef Origem
  #define Origem "..\build\ES3_artefacts\Release"
#endif

[Setup]
AppId={{5F0C6D2E-8A53-4B0B-9C6E-E53A11F0E531}
AppName=ES3
AppVersion={#Versao}
AppVerName=ES3 {#Versao}
AppPublisher=ES3 Project
DefaultDirName={commonpf64}\ES3
DisableWelcomePage=no
DisableDirPage=yes
DisableProgramGroupPage=yes
PrivilegesRequired=admin
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0
OutputBaseFilename=ES3-{#Versao}-Instalador
Compression=lzma2/max
SolidCompression=yes
WizardStyle=modern
SetupIconFile=..\resources\icons\es3.ico
UninstallDisplayIcon={app}\ES3.exe
UninstallDisplayName=ES3
; Nunca fecha programas sozinho: o FL Studio poderia ter um projeto sem salvar. Ver PrepareToInstall.
CloseApplications=no
RestartApplications=no
ShowLanguageDialog=no
UsedUserAreasWarning=no
VersionInfoVersion={#Versao}
VersionInfoDescription=Instalador do ES3
VersionInfoCompany=ES3 Project

[Languages]
Name: "ptbr"; MessagesFile: "compiler:Languages\BrazilianPortuguese.isl"

[Messages]
WelcomeLabel2=Este assistente instala o sintetizador [name/ver].%n%nSe o FL Studio ou o ES3 estiver aberto, salve seu trabalho e feche o programa antes de continuar.
FinishedLabel=O ES3 foi instalado.%n%nNo FL Studio, abra Options > Manage plugins e clique em "Find installed plugins" para que ele apareça na lista de plugins.
FinishedLabelNoIcons=O ES3 foi instalado.%n%nNo FL Studio, abra Options > Manage plugins e clique em "Find installed plugins" para que ele apareça na lista de plugins.

[Components]
Name: "vst3"; Description: "Plugin VST3 (para o FL Studio e outros programas de música)"; Types: full custom; Flags: fixed
Name: "programa"; Description: "Programa independente (toca sem o FL Studio)"; Types: full custom

[Files]
; O VST3 e instalado como arquivo unico, o formato aceito por todas as versoes do FL Studio.
Source: "{#Origem}\VST3\ES3.vst3\Contents\x86_64-win\ES3.vst3"; DestDir: "{commoncf64}\VST3"; Components: vst3; Flags: ignoreversion
Source: "{#Origem}\Standalone\ES3.exe"; DestDir: "{app}"; Components: programa; Flags: ignoreversion
Source: "..\docs\LEIA-ME.txt"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\LICENSE"; DestDir: "{app}\Licencas"; DestName: "ES3-AGPL-3.0.txt"; Flags: ignoreversion
Source: "..\docs\LICENCAS.md"; DestDir: "{app}\Licencas"; DestName: "Componentes.txt"; Flags: ignoreversion
Source: "..\docs\LICENCAS-DE-TERCEIROS.txt"; DestDir: "{app}\Licencas"; Flags: ignoreversion
Source: "..\resources\fonts\LICENCA-*.txt"; DestDir: "{app}\Licencas"; Flags: ignoreversion

[Icons]
Name: "{commonprograms}\ES3"; Filename: "{app}\ES3.exe"; Components: programa

[Run]
Filename: "{app}\LEIA-ME.txt"; Description: "Ler as instruções de uso no FL Studio"; Flags: postinstall shellexec skipifsilent
Filename: "{app}\ES3.exe"; Description: "Abrir o programa independente agora"; Flags: postinstall nowait skipifsilent unchecked; Components: programa

[UninstallDelete]
; ajustes de audio e MIDI do programa independente
Type: files; Name: "{userappdata}\ES3\ES3.settings"
Type: dirifempty; Name: "{userappdata}\ES3"
Type: dirifempty; Name: "{app}"

[Code]
function Plugin(): String;   begin Result := ExpandConstant('{commoncf64}\VST3\ES3.vst3'); end;
function Programa(): String; begin Result := ExpandConstant('{commonpf64}\ES3\ES3.exe'); end;

// Um arquivo carregado por outro programa nao pode ser aberto para escrita.
function EmUso(const Arquivo: String): Boolean;
var
  F: TFileStream;
begin
  Result := False;
  if not FileExists(Arquivo) then Exit;
  try
    F := TFileStream.Create(Arquivo, fmOpenReadWrite or fmShareExclusive);
    F.Free;
  except
    Result := True;
  end;
end;

function Liberado(): Boolean;
begin
  Result := True;
  while EmUso(Plugin()) or EmUso(Programa()) do
    if SuppressibleMsgBox('O ES3 está sendo usado agora.' + #13#10#13#10 + 'Salve seu trabalho, feche o FL Studio e o ES3 e clique em Repetir.',
                          mbError, MB_RETRYCANCEL, IDCANCEL) <> IDRETRY then
    begin
      Result := False;
      Exit;
    end;
end;

function PrepareToInstall(var NeedsRestart: Boolean): String;
begin
  Result := '';
  if not Liberado() then Result := 'Nada foi alterado. Feche o FL Studio e o ES3 e execute o instalador novamente.';
end;

procedure CurStepChanged(CurStep: TSetupStep);
begin
  // Uma copia manual anterior pode ter deixado o ES3 no formato de pasta, que impediria gravar o arquivo.
  if (CurStep = ssInstall) and DirExists(Plugin()) then DelTree(Plugin(), True, True, True);
end;

function InitializeUninstall(): Boolean;
begin
  Result := Liberado();
end;

procedure CurUninstallStepChanged(CurUninstallStep: TUninstallStep);
var
  Pasta: String;
begin
  if (CurUninstallStep <> usPostUninstall) or UninstallSilent() then Exit;
  Pasta := ExpandConstant('{userdocs}\ES3');
  if DirExists(Pasta) then
    if MsgBox('Os presets que você salvou estão nesta pasta:' + #13#10#13#10 + Pasta + #13#10#13#10 +
              'Deseja apagar também essa pasta inteira? Escolha Não para guardar seus sons.',
              mbConfirmation, MB_YESNO or MB_DEFBUTTON2) = IDYES then DelTree(Pasta, True, True, True);
end;
