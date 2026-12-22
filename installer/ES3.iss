; Instalador do ES3 para Windows 10 e 11 de 64 bits. Feito com o Inno Setup 6.
;
;   ISCC /DVersao=1.5.0 /DOrigem=..\build\ES3_artefacts\Release /DImagens=..\dist\imagens /O..\dist installer\ES3.iss
;
; As imagens vem de resources\installer; tools\empacotar.ps1 as converte para .bmp e chama este arquivo.
;
; Por que pede permissao de administrador: o FL Studio so procura plugins VST3 na pasta do sistema
; (C:\Program Files\Common Files\VST3), e gravar nela exige essa permissao.
;
; Atualizacoes: AppId nunca muda. E ele que faz cada instalador novo reconhecer o ES3 ja instalado e se sobrepor a ele.

#ifndef Versao
  #define Versao "1.5.0"
#endif
#ifndef Origem
  #define Origem "..\build\ES3_artefacts\Release"
#endif
#ifndef Portugues
  #define Portugues "compiler:Languages\BrazilianPortuguese.isl"
#endif
#ifndef Imagens
  #define Imagens "..\dist\imagens"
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
WizardImageFile={#Imagens}\lateral-202.bmp,{#Imagens}\lateral-252.bmp,{#Imagens}\lateral-303.bmp,{#Imagens}\lateral-353.bmp,{#Imagens}\lateral-404.bmp
WizardSmallImageFile={#Imagens}\simbolo-058.bmp,{#Imagens}\simbolo-073.bmp,{#Imagens}\simbolo-087.bmp,{#Imagens}\simbolo-102.bmp,{#Imagens}\simbolo-116.bmp
SetupIconFile=..\resources\icons\es3.ico
SetupMutex=ES3Instalador
UninstallDisplayIcon={app}\ES3.exe
UninstallDisplayName=ES3
; Nunca fecha programas sozinho: o FL Studio poderia ter um projeto sem salvar. Ver PrepareToInstall.
CloseApplications=no
RestartApplications=no
ShowLanguageDialog=yes
UsedUserAreasWarning=no
VersionInfoVersion={#Versao}
VersionInfoProductName=ES3
VersionInfoProductVersion={#Versao}
VersionInfoDescription=Instalador do ES3
VersionInfoCompany=ES3 Project
VersionInfoCopyright=Projeto livre e gratuito (GNU AGPL 3)

[Languages]
Name: "ptbr"; MessagesFile: "{#Portugues}"
Name: "en"; MessagesFile: "compiler:Default.isl"

[Messages]
ptbr.WelcomeLabel1=Bem-vindo ao [name/ver]
en.WelcomeLabel1=Welcome to [name/ver]
ptbr.WelcomeLabel2=O ES3 é um sintetizador de três osciladores inspirado no comportamento do ES2 clássico do Logic. O objetivo é manter vivos aquele som e aquele jeito de trabalhar no Windows, como plugin VST3 e como programa independente, e abrir os presets originais do ES2 (.pst).%n%nÉ um projeto independente e sem fins lucrativos, sem ligação com nenhuma empresa. Criador geral: Peter Afton. Programador e co-criador: Adriel Gibran.%n%nO ES3 é gratuito, e você não deve ter pagado por ele. Se alguém cobrou, peça seu dinheiro de volta.%n%nO ES3 não é um produto oficial da Apple e não tem vínculo com ela. ES2 e Logic são marcas da Apple Inc.%n%nAntes de continuar, salve seu trabalho e feche o FL Studio.
en.WelcomeLabel2=ES3 is a three-oscillator synthesizer inspired by the behaviour of the classic ES2 from Logic. Its goal is to keep that sound and that way of working alive on Windows, as a VST3 plugin and as a standalone program, and to open original ES2 presets (.pst).%n%nIt is an independent, non-profit project, not tied to any company. General creator: Peter Afton. Programmer and co-creator: Adriel Gibran.%n%nES3 is free, and you should not have paid for it. If someone charged you, ask for your money back.%n%nES3 is not an official Apple product and is not affiliated with Apple. ES2 and Logic are trademarks of Apple Inc.%n%nBefore you continue, save your work and close your music software.
ptbr.FinishedHeadingLabel=O ES3 está instalado
en.FinishedHeadingLabel=ES3 is installed
ptbr.FinishedLabel=No FL Studio, abra Options > Manage plugins e clique em "Find installed plugins" para que o ES3 apareça na lista de plugins.%n%nSe você já usava uma versão anterior, seus projetos, presets e Digiwaves continuam como estavam.
ptbr.FinishedLabelNoIcons=No FL Studio, abra Options > Manage plugins e clique em "Find installed plugins" para que o ES3 apareça na lista de plugins.%n%nSe você já usava uma versão anterior, seus projetos, presets e Digiwaves continuam como estavam.
en.FinishedLabel=In FL Studio, open Options > Manage plugins and click "Find installed plugins" so that ES3 shows up in the plugin list.%n%nIf you were using an earlier version, your projects, presets and Digiwaves are unchanged.
en.FinishedLabelNoIcons=In FL Studio, open Options > Manage plugins and click "Find installed plugins" so that ES3 shows up in the plugin list.%n%nIf you were using an earlier version, your projects, presets and Digiwaves are unchanged.

[CustomMessages]
ptbr.ComponentePlugin=Plugin VST3 (para o FL Studio e outros programas de música)
en.ComponentePlugin=VST3 plugin (for FL Studio and other music software)
ptbr.ComponentePrograma=Programa independente (toca sem o FL Studio)
en.ComponentePrograma=Standalone program (plays without a host)
ptbr.LerInstrucoes=Ler as instruções de uso
en.LerInstrucoes=Read the instructions
ptbr.AbrirPrograma=Abrir o programa independente agora
en.AbrirPrograma=Open the standalone program now
ptbr.Instrucoes=LEIA-ME.txt
en.Instrucoes=READ-ME.txt
ptbr.JaInstalado=O ES3 já está neste computador
en.JaInstalado=ES3 is already on this computer
ptbr.Versoes=Versão instalada: %1. Versão deste instalador: %2.
en.Versoes=Installed version: %1. Version of this installer: %2.
ptbr.OQueFazer=O que você quer fazer? Seus projetos, presets, soundbanks e Digiwaves são mantidos ao atualizar.
en.OQueFazer=What would you like to do? Your projects, presets, soundbanks and Digiwaves are kept when updating.
ptbr.Atualizar=Atualizar para a versão %1
en.Atualizar=Update to version %1
ptbr.Reinstalar=Instalar de novo a versão %1
en.Reinstalar=Install version %1 again
ptbr.Voltar=Voltar para a versão %1, mais antiga que a instalada
en.Voltar=Go back to version %1, older than the installed one
ptbr.Desinstalar=Desinstalar o ES3
en.Desinstalar=Uninstall ES3
ptbr.SemDesinstalador=O desinstalador do ES3 não foi encontrado. Escolha instalar de novo e depois repita a desinstalação.
en.SemDesinstalador=The ES3 uninstaller was not found. Choose to install again and then repeat the uninstallation.
ptbr.EmUso=O ES3 está sendo usado agora.%n%nSalve seu trabalho, feche o FL Studio e o ES3 e clique em Repetir.
en.EmUso=ES3 is in use right now.%n%nSave your work, close your music software and ES3, and click Retry.
ptbr.NadaMudou=Nada foi alterado. Feche o FL Studio e o ES3 e execute o instalador novamente.
en.NadaMudou=Nothing was changed. Close your music software and ES3 and run the installer again.
ptbr.ApagarPasta=Os presets, os soundbanks e as Digiwaves que você guardou estão nesta pasta:%n%n%1%n%nDeseja apagar também essa pasta inteira? Escolha Não para guardar os seus sons.
en.ApagarPasta=The presets, soundbanks and Digiwaves you stored are in this folder:%n%n%1%n%nDo you also want to delete that entire folder? Choose No to keep your sounds.

[Components]
Name: "vst3"; Description: "{cm:ComponentePlugin}"; Types: full custom; Flags: fixed
Name: "programa"; Description: "{cm:ComponentePrograma}"; Types: full custom

[Files]
; O VST3 e instalado como arquivo unico, o formato aceito por todas as versoes do FL Studio.
Source: "{#Origem}\VST3\ES3.vst3\Contents\x86_64-win\ES3.vst3"; DestDir: "{commoncf64}\VST3"; Components: vst3; Flags: ignoreversion
Source: "{#Origem}\Standalone\ES3.exe"; DestDir: "{app}"; Components: programa; Flags: ignoreversion
Source: "..\docs\LEIA-ME.txt"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\docs\READ-ME.txt"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\LICENSE"; DestDir: "{app}\Licencas"; DestName: "ES3-AGPL-3.0.txt"; Flags: ignoreversion
Source: "..\docs\LICENCAS.md"; DestDir: "{app}\Licencas"; DestName: "Componentes.txt"; Flags: ignoreversion
Source: "..\docs\LICENCAS-DE-TERCEIROS.txt"; DestDir: "{app}\Licencas"; Flags: ignoreversion
Source: "..\resources\fonts\LICENCA-*.txt"; DestDir: "{app}\Licencas"; Flags: ignoreversion

[Icons]
Name: "{commonprograms}\ES3"; Filename: "{app}\ES3.exe"; Components: programa

[Run]
Filename: "{app}\{cm:Instrucoes}"; Description: "{cm:LerInstrucoes}"; Flags: postinstall shellexec skipifsilent
Filename: "{app}\ES3.exe"; Description: "{cm:AbrirPrograma}"; Flags: postinstall nowait skipifsilent unchecked; Components: programa

[UninstallDelete]
; preferencias do ES3 e ajustes de audio e MIDI do programa independente
Type: files; Name: "{userappdata}\ES3\Preferencias.xml"
Type: files; Name: "{userappdata}\ES3\ES3.settings"
Type: dirifempty; Name: "{userappdata}\ES3"
Type: dirifempty; Name: "{app}"

[Code]
const
  Registro = 'Software\Microsoft\Windows\CurrentVersion\Uninstall\{5F0C6D2E-8A53-4B0B-9C6E-E53A11F0E531}_is1';

var
  Escolha: TInputOptionWizardPage;       // so existe quando ja ha um ES3 instalado
  Removido: Boolean;

function Plugin(): String;   begin Result := ExpandConstant('{commoncf64}\VST3\ES3.vst3'); end;
function Programa(): String; begin Result := ExpandConstant('{commonpf64}\ES3\ES3.exe'); end;

function DoRegistro(const Nome: String): String;
begin
  if not RegQueryStringValue(HKLM, Registro, Nome, Result) then Result := '';
end;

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
    if SuppressibleMsgBox(CustomMessage('EmUso'), mbError, MB_RETRYCANCEL, IDCANCEL) <> IDRETRY then
    begin
      Result := False;
      Exit;
    end;
end;

// ---- quando ja ha um ES3 instalado: atualizar ou desinstalar
function TextoDaInstalacao(const Instalada: String): String;
var
  Antiga, Nova: Int64;
begin
  Result := CustomMessage('Atualizar');
  if StrToVersion(Instalada, Antiga) and StrToVersion('{#Versao}', Nova) then
  begin
    if ComparePackedVersion(Antiga, Nova) = 0 then Result := CustomMessage('Reinstalar');
    if ComparePackedVersion(Antiga, Nova) > 0 then Result := CustomMessage('Voltar');
  end;
  Result := FmtMessage(Result, ['{#Versao}']);
end;

procedure InitializeWizard();
var
  Instalada: String;
begin
  WizardForm.WelcomeLabel1.Font.Color := $4A3A0E;
  WizardForm.FinishedHeadingLabel.Font.Color := $4A3A0E;
  WizardForm.WelcomeLabel2.Height := WizardForm.WelcomePage.Height - WizardForm.WelcomeLabel2.Top;

  Instalada := DoRegistro('DisplayVersion');
  if Instalada = '' then Exit;
  Escolha := CreateInputOptionPage(wpWelcome, CustomMessage('JaInstalado'), FmtMessage(CustomMessage('Versoes'), [Instalada, '{#Versao}']),
                                   CustomMessage('OQueFazer'), True, False);
  Escolha.Add(TextoDaInstalacao(Instalada));
  Escolha.Add(CustomMessage('Desinstalar'));
  Escolha.SelectedValueIndex := 0;
end;

// Chama o desinstalador que ja esta no computador. Verdadeiro quando ele foi ate o fim.
function Remover(): Boolean;
var
  Arquivo: String;
  Codigo: Integer;
begin
  Result := False;
  Arquivo := RemoveQuotes(DoRegistro('UninstallString'));
  if not FileExists(Arquivo) then
  begin
    MsgBox(CustomMessage('SemDesinstalador'), mbError, MB_OK);
    Exit;
  end;
  WizardForm.Enabled := False;
  try
    if Exec(Arquivo, '', '', SW_SHOWNORMAL, ewWaitUntilTerminated, Codigo) then Result := Codigo = 0;
  finally
    WizardForm.Enabled := True;
  end;
end;

function NextButtonClick(CurPageID: Integer): Boolean;
begin
  Result := True;
  if Escolha <> nil then
    if (CurPageID = Escolha.ID) and (Escolha.SelectedValueIndex = 1) then
    begin
      Result := False;
      Removido := Remover();
      if Removido then WizardForm.Close;
    end;
end;

procedure CancelButtonClick(CurPageID: Integer; var Cancel, Confirm: Boolean);
begin
  if Removido then Confirm := False;
end;

// ---- instalar
function PrepareToInstall(var NeedsRestart: Boolean): String;
begin
  Result := '';
  if not Liberado() then Result := CustomMessage('NadaMudou');
end;

procedure CurStepChanged(CurStep: TSetupStep);
begin
  // Uma copia manual anterior pode ter deixado o ES3 no formato de pasta, que impediria gravar o arquivo.
  if (CurStep = ssInstall) and DirExists(Plugin()) then DelTree(Plugin(), True, True, True);
end;

// ---- desinstalar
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
    if MsgBox(FmtMessage(CustomMessage('ApagarPasta'), [Pasta]), mbConfirmation, MB_YESNO or MB_DEFBUTTON2) = IDYES then DelTree(Pasta, True, True, True);
end;
