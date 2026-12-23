; Instalador do ES3 para Windows 10 e 11 de 64 bits. Feito com o Inno Setup 6.
;
;   ISCC /DVersao=1.5.3 /DOrigem=..\build\ES3_artefacts\Release /DPreparo=..\dist\preparo /O..\dist installer\ES3.iss
;
; tools\empacotar.ps1 chama este arquivo depois de encher a pasta "preparo": as imagens de resources\installer em .bmp, os termos de uso de
; docs\ em .rtf e a traducao do proprio Inno Setup, corrigida.
;
; Por que pede permissao de administrador: o FL Studio so procura plugins VST3 na pasta do sistema
; (C:\Program Files\Common Files\VST3), e gravar nela exige essa permissao.
;
; Atualizacoes: AppId nunca muda. E ele que faz cada instalador novo reconhecer o ES3 ja instalado e se sobrepor a ele.

#ifndef Versao
  #define Versao "1.5.3"
#endif
#ifndef Origem
  #define Origem "..\build\ES3_artefacts\Release"
#endif
#ifndef Preparo
  #define Preparo "..\dist\preparo"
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
WizardImageFile={#Preparo}\lateral-202.bmp,{#Preparo}\lateral-252.bmp,{#Preparo}\lateral-303.bmp,{#Preparo}\lateral-353.bmp,{#Preparo}\lateral-404.bmp
WizardSmallImageFile={#Preparo}\simbolo-058.bmp,{#Preparo}\simbolo-073.bmp,{#Preparo}\simbolo-087.bmp,{#Preparo}\simbolo-102.bmp,{#Preparo}\simbolo-116.bmp
SetupIconFile=..\resources\icons\es3.ico
SetupMutex=ES3Instalador
UninstallDisplayIcon={app}\ES3.ico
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
Name: "ptbr"; MessagesFile: "{#Preparo}\portugues.isl"; LicenseFile: "{#Preparo}\TERMOS-DE-USO.rtf"
Name: "en"; MessagesFile: "compiler:Default.isl"; LicenseFile: "{#Preparo}\TERMS-OF-USE.rtf"

[Messages]
ptbr.WelcomeLabel1=Bem-vindo ao [name/ver]
en.WelcomeLabel1=Welcome to [name/ver]
ptbr.WelcomeLabel2=O ES3 é um sintetizador de três osciladores inspirado no comportamento do ES2 clássico do Logic. O objetivo é manter vivos aquele som e aquele jeito de trabalhar no Windows, como plugin VST3 e como programa independente, e abrir os presets originais do ES2 (.pst).%n%nÉ um projeto independente e sem fins lucrativos, sem ligação com nenhuma empresa. Criador geral: Peter Afton. Programador e co-criador: Adriel Gibran.%n%nO ES3 é gratuito, e você não deve ter pagado por ele. Se alguém cobrou, peça seu dinheiro de volta.%n%nO ES3 não é um produto oficial da Apple e não tem vínculo com ela. ES2 e Logic são marcas da Apple Inc.%n%nAntes de continuar, salve seu trabalho e feche o FL Studio.
en.WelcomeLabel2=ES3 is a three-oscillator synthesizer inspired by the behaviour of the classic ES2 from Logic. Its goal is to keep that sound and that way of working alive on Windows, as a VST3 plugin and as a standalone program, and to open original ES2 presets (.pst).%n%nIt is an independent, non-profit project, not tied to any company. General creator: Peter Afton. Programmer and co-creator: Adriel Gibran.%n%nES3 is free, and you should not have paid for it. If someone charged you, ask for your money back.%n%nES3 is not an official Apple product and is not affiliated with Apple. ES2 and Logic are trademarks of Apple Inc.%n%nBefore you continue, save your work and close your music software.
ptbr.WizardLicense=Termos de uso
en.WizardLicense=Terms of use
ptbr.LicenseLabel=Leia antes de continuar. Os termos também ficam na pasta do ES3 e na tela de Ajuda.
en.LicenseLabel=Please read before you continue. The terms are also kept in the ES3 folder and on the Help screen.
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
ptbr.Declaracao=Declaro que tenho o sintetizador original ES2 por meios legais, que os arquivos que eu importar no ES3 foram gerados por mim no meu Mac e que instalo o ES3 para uso pessoal, de estudo ou de criação musical. Sei que o ES3 não pode ser vendido e que o uso que eu fizer dele é responsabilidade minha, e não dos desenvolvedores.
en.Declaracao=I declare that I have the original ES2 synthesizer by legal means, that the files I import into ES3 were generated by me on my Mac, and that I install ES3 for personal, study or music-making use. I understand that ES3 may not be sold and that the use I make of it is my responsibility, not the developers'.
ptbr.Aceite=Li os termos de uso, concordo com eles e confirmo esta declaração
en.Aceite=I have read the terms of use, agree to them and confirm this declaration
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
Source: "..\resources\icons\es3.ico"; DestDir: "{app}"; DestName: "ES3.ico"; Flags: ignoreversion
Source: "..\docs\LEIA-ME.txt"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\docs\READ-ME.txt"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\docs\TERMOS-DE-USO.txt"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\docs\TERMS-OF-USE.txt"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\LICENSE"; DestDir: "{app}\Licencas"; DestName: "ES3-AGPL-3.0.txt"; Flags: ignoreversion
Source: "..\docs\LICENCAS.md"; DestDir: "{app}\Licencas"; DestName: "Componentes.txt"; Flags: ignoreversion
Source: "..\docs\LICENCAS-DE-TERCEIROS.txt"; DestDir: "{app}\Licencas"; Flags: ignoreversion
Source: "..\resources\fonts\LICENCA-*.txt"; DestDir: "{app}\Licencas"; Flags: ignoreversion

[Icons]
Name: "{commonprograms}\ES3"; Filename: "{app}\ES3.exe"; IconFilename: "{app}\ES3.ico"; Components: programa

[Run]
Filename: "{sys}\ie4uinit.exe"; Parameters: "-show"; Flags: runhidden nowait runasoriginaluser skipifdoesntexist
Filename: "{app}\{cm:Instrucoes}"; Description: "{cm:LerInstrucoes}"; Flags: postinstall shellexec skipifsilent
Filename: "{app}\ES3.exe"; Description: "{cm:AbrirPrograma}"; Flags: postinstall nowait skipifsilent unchecked; Components: programa

[UninstallDelete]
; preferencias, ajustes de som e MIDI do programa independente, aviso de versao nova e a lista dos presets de fabrica ja entregues
Type: files; Name: "{userappdata}\ES3\Preferencias.xml"
Type: files; Name: "{userappdata}\ES3\ES3.settings"
Type: files; Name: "{userappdata}\ES3\Versao nova.xml"
Type: files; Name: "{userappdata}\ES3\Presets de fabrica.txt"
Type: dirifempty; Name: "{userappdata}\ES3"
Type: dirifempty; Name: "{app}"

[Code]
const
  Registro = 'Software\Microsoft\Windows\CurrentVersion\Uninstall\{5F0C6D2E-8A53-4B0B-9C6E-E53A11F0E531}_is1';

var
  Escolha: TInputOptionWizardPage;       // so existe quando ja ha um ES3 instalado
  Aceite: TNewCheckBox;                  // a caixa da pagina de termos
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

// ---- termos de uso
// A pagina e a do proprio Inno Setup, com uma caixa para marcar no lugar das duas opcoes. As opcoes continuam la, escondidas: sao elas que
// liberam o botao Avancar, e a instalacao silenciosa as aceita sozinha.
procedure AceiteMudou(Sender: TObject);
begin
  WizardForm.LicenseAcceptedRadio.Checked := Aceite.Checked;
  WizardForm.LicenseNotAcceptedRadio.Checked := not Aceite.Checked;
end;

procedure PrepararTermos();
var
  Texto: TRichEditViewer;
  Declaracao: TNewStaticText;
begin
  Texto := WizardForm.LicenseMemo;
  Aceite := TNewCheckBox.Create(WizardForm);
  Aceite.Parent := WizardForm.LicensePage;
  Aceite.SetBounds(Texto.Left, WizardForm.LicensePage.ClientHeight - ScaleY(23), Texto.Width, ScaleY(17));
  Aceite.Anchors := [akLeft, akRight, akBottom];
  Aceite.Caption := CustomMessage('Aceite');
  Aceite.OnClick := @AceiteMudou;

  Declaracao := TNewStaticText.Create(WizardForm);
  Declaracao.Parent := WizardForm.LicensePage;
  Declaracao.AutoSize := False;
  Declaracao.WordWrap := True;
  Declaracao.Width := Texto.Width;
  Declaracao.Caption := CustomMessage('Declaracao');
  Declaracao.AdjustHeight();
  Declaracao.Left := Texto.Left;
  Declaracao.Top := Aceite.Top - Declaracao.Height - ScaleY(7);
  Declaracao.Anchors := [akLeft, akRight, akBottom];

  Texto.Top := WizardForm.LicenseLabel1.Top;
  Texto.Height := Declaracao.Top - ScaleY(9) - Texto.Top;
  WizardForm.LicenseLabel1.Visible := False;
  WizardForm.LicenseAcceptedRadio.Visible := False;
  WizardForm.LicenseNotAcceptedRadio.Visible := False;
end;

procedure InitializeWizard();
var
  Instalada: String;
begin
  PrepararTermos();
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

// Avisa o Windows de que a figura do programa mudou. A barra de tarefas e o Gerenciador de Tarefas a buscam pelo caminho e, sem isto, um ES3
// fixado na barra continua com a figura da versao antiga. O programa faz o mesmo na primeira vez que abre (src/standalone/App.cpp).
type
  TDadosDaFigura = record
    Icone: LongWord;
    Indice: Integer;
    Atributos: LongWord;
    Nome: array[0..259] of Char;
    Tipo: array[0..79] of Char;
  end;

function SHGetFileInfo(Arquivo: String; Atributos: LongWord; var Dados: TDadosDaFigura; Tamanho, Opcoes: LongWord): LongWord;
  external 'SHGetFileInfoW@shell32.dll stdcall';
procedure SHUpdateImage(Arquivo: String; Indice: Integer; Opcoes: LongWord; Figura: Integer); external 'SHUpdateImageW@shell32.dll stdcall';
procedure MudouArquivo(Evento: Integer; Opcoes: LongWord; Arquivo: String; Nada: LongWord); external 'SHChangeNotify@shell32.dll stdcall';
procedure MudouTudo(Evento: Integer; Opcoes, Nada1, Nada2: LongWord); external 'SHChangeNotify@shell32.dll stdcall';

procedure RenovarFigura();
var
  Dados: TDadosDaFigura;
begin
  if not FileExists(Programa()) then Exit;
  if SHGetFileInfo(Programa(), 0, Dados, SizeOf(Dados), $4000 {SHGFI_SYSICONINDEX}) <> 0 then SHUpdateImage(Programa(), 0, 0, Dados.Indice);
  MudouArquivo($2000 {SHCNE_UPDATEITEM}, $1005 {SHCNF_PATHW e SHCNF_FLUSH}, Programa(), 0);
  // por ultimo: a barra do Windows 11 so busca as figuras de novo com este aviso, e ele precisa chegar depois da troca
  MudouTudo($08000000 {SHCNE_ASSOCCHANGED}, $1000 {SHCNF_FLUSH}, 0, 0);
end;

procedure CurStepChanged(CurStep: TSetupStep);
begin
  if CurStep = ssPostInstall then RenovarFigura();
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
