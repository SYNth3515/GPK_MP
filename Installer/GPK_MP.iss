; GPK_MP: мультиплеер и моды для "Корсары - ГПК rev.3" (1.3.2). Собирается BuildInstaller.bat (Inno Setup 6/7)
#define MyAppName "GPK_MP"
#ifndef AppVersion
  #define AppVersion "1.0.0"
#endif
#ifndef SourceDir
  #define SourceDir "D:\Repo\GPK_MP\GPK_MP"
#endif
#define GameUninstKey "Software\Microsoft\Windows\CurrentVersion\Uninstall\Корсары - ГПК rev.3_is1"
#define ShortcutName "Корсары ГПК - Мультиплеер"

[Setup]
AppId={{B72F6C21-9E43-4D81-A7C2-5F39B2A61480}
AppName={#MyAppName}
AppVersion={#AppVersion}
AppPublisher=GPK_MP Team
; папка игры ищется сама (FindGameDir); путь прошлой установки мода важнее
DefaultDirName={code:GetDefaultGameDir}
UsePreviousAppDir=yes
DirExistsWarning=no
AppendDefaultDirName=no
DefaultGroupName=GPK_MP
DisableProgramGroupPage=yes
DisableWelcomePage=no
WizardStyle=modern

PrivilegesRequired=admin
PrivilegesRequiredOverridesAllowed=dialog

OutputDir=D:\Repo\GPK_MP\Installer
OutputBaseFilename=GPK_MP_Setup_{#AppVersion}

Compression=lzma2
SolidCompression=yes

Uninstallable=yes
UninstallDisplayName=GPK_MP
SetupLogging=yes

CloseApplications=yes
RestartApplications=no

[Languages]
Name: "russian"; MessagesFile: "compiler:Languages\Russian.isl"

[Tasks]
Name: "desktopicon"; Description: "Ярлык на рабочем столе (запуск через GPK ModLoader)"; GroupDescription: "Ярлыки:"

[Files]
; настройки модлоадера игрока (выбранные моды) не перезаписываются
Source: "{#SourceDir}\*"; DestDir: "{app}"; Excludes: "\modloader.ini"; \
    Flags: ignoreversion recursesubdirs createallsubdirs
Source: "{#SourceDir}\modloader.ini"; DestDir: "{app}"; Flags: onlyifdoesntexist skipifsourcedoesntexist

[Icons]
; ярлык на модлоадер, не на engine.exe: моды собираются и игра запускается им
Name: "{autodesktop}\{#ShortcutName}"; Filename: "{app}\GPK_ModLoader.exe"; WorkingDir: "{app}"; \
    IconFilename: "{app}\GPK_ModLoader.exe"; Tasks: desktopicon
Name: "{autoprograms}\{#ShortcutName}"; Filename: "{app}\GPK_ModLoader.exe"; WorkingDir: "{app}"

[Run]
Filename: "{app}\GPK_ModLoader.exe"; WorkingDir: "{app}"; Description: "Запустить GPK ModLoader"; \
    Flags: nowait postinstall skipifsilent unchecked

[Code]

var
  GameDirCache: String;
  GameDirSearched: Boolean;

// папка похожа на игру: engine.exe и RESOURCE рядом
function IsGameDir(const Dir: String): Boolean;
begin
  Result := (Dir <> '') and FileExists(AddBackslash(Dir) + 'engine.exe') and DirExists(AddBackslash(Dir) + 'RESOURCE');
end;

function TryDir(const Dir: String; var Found: String): Boolean;
var
  D: String;
begin
  Result := False;
  D := RemoveBackslashUnlessRoot(Trim(Dir));
  if (Found = '') and IsGameDir(D) then
  begin
    Found := D;
    Result := True;
  end;
end;

// путь из записи деинсталлятора (InstallLocation или "Inno Setup: App Path")
function TryUninstKey(RootKey: Integer; const Key: String; var Found: String): Boolean;
var
  S: String;
begin
  Result := False;
  if RegQueryStringValue(RootKey, Key, 'InstallLocation', S) then
    Result := TryDir(S, Found);
  if (not Result) and RegQueryStringValue(RootKey, Key, 'Inno Setup: App Path', S) then
    Result := TryDir(S, Found);
end;

// все программы в "Установка и удаление": ГПК / Город потерянных кораблей
procedure ScanUninstall(RootKey: Integer; var Found: String);
var
  Names: TArrayOfString;
  I: Integer;
  Base, Disp: String;
begin
  Base := 'Software\Microsoft\Windows\CurrentVersion\Uninstall';
  if not RegGetSubkeyNames(RootKey, Base, Names) then exit;
  for I := 0 to GetArrayLength(Names) - 1 do
  begin
    if Found <> '' then exit;
    if RegQueryStringValue(RootKey, Base + '\' + Names[I], 'DisplayName', Disp) then
    begin
      if (Pos('ГПК', Disp) > 0) or (Pos('потерянных кораблей', AnsiLowercase(Disp)) > 0) or
         (Pos('city of abandoned ships', Lowercase(Disp)) > 0) then
        TryUninstKey(RootKey, Base + '\' + Names[I], Found);
    end;
  end;
end;

function FindGameDir(): String;
var
  Found, D, Drives: String;
  I: Integer;
begin
  Found := '';
  // 1) запись деинсталлятора игры (32- и 64-битный реестр, машина и пользователь)
  TryUninstKey(HKLM32, '{#GameUninstKey}', Found);
  if IsWin64 then TryUninstKey(HKLM64, '{#GameUninstKey}', Found);
  TryUninstKey(HKCU, '{#GameUninstKey}', Found);
  // 2) любая запись с ГПК в названии
  if Found = '' then ScanUninstall(HKLM32, Found);
  if (Found = '') and IsWin64 then ScanUninstall(HKLM64, Found);
  if Found = '' then ScanUninstall(HKCU, Found);
  // 3) обычные места установки на всех дисках
  if Found = '' then
  begin
    TryDir(ExpandConstant('{commonpf32}') + '\Корсары - ГПК rev.3', Found);
    TryDir(ExpandConstant('{commonpf}') + '\Корсары - ГПК rev.3', Found);
    Drives := 'CDEFGH';
    for I := 1 to Length(Drives) do
    begin
      D := Copy(Drives, I, 1) + ':\';
      if (Found = '') and DirExists(D) then
      begin
        TryDir(D + 'Games\Корсары - ГПК rev.3', Found);
        TryDir(D + 'Games\GPK', Found);
        TryDir(D + 'Games\Корсары ГПК', Found);
        TryDir(D + 'Корсары - ГПК rev.3', Found);
        TryDir(D + 'GPK', Found);
        TryDir(D + 'Program Files (x86)\Корсары - ГПК rev.3', Found);
        TryDir(D + 'Program Files\Корсары - ГПК rev.3', Found);
      end;
    end;
  end;
  Result := Found;
end;

function GetDefaultGameDir(Param: String): String;
begin
  if not GameDirSearched then
  begin
    GameDirCache := FindGameDir();
    GameDirSearched := True;
    if GameDirCache <> '' then Log('GPK_MP: game found in ' + GameDirCache)
    else Log('GPK_MP: game not found automatically');
  end;
  if GameDirCache <> '' then Result := GameDirCache
  else Result := ExpandConstant('{commonpf32}') + '\Корсары - ГПК rev.3';
end;

procedure CurPageChanged(CurPageID: Integer);
begin
  if CurPageID = wpSelectDir then
  begin
    if GameDirCache = '' then
      WizardForm.SelectDirLabel.Caption :=
        'Папка с игрой "Корсары - ГПК rev.3" (1.3.2) не найдена автоматически.' + #13#10 +
        'Укажите её вручную: в ней лежат engine.exe и папка RESOURCE.'
    else
      WizardForm.SelectDirLabel.Caption :=
        'Найдена папка с игрой "Корсары - ГПК rev.3". Мод будет установлен в неё.' + #13#10 +
        'Если игра стоит в другом месте, укажите её папку (с engine.exe и RESOURCE).';
  end;
end;

function NextButtonClick(CurPageID: Integer): Boolean;
begin
  Result := True;

  if CurPageID = wpSelectDir then
  begin
    if not DirExists(WizardDirValue) then
    begin
      MsgBox(
        'Указанная папка игры не существует!' + #13#10 +
        'Выберите папку "Корсары - ГПК rev.3".',
        mbError, MB_OK
      );
      Result := False;
      exit;
    end;
    if not IsGameDir(WizardDirValue) then
    begin
      Result := MsgBox(
        'В этой папке нет engine.exe и папки RESOURCE: похоже, это не папка игры.' + #13#10 +
        'Всё равно установить сюда?',
        mbConfirmation, MB_YESNO or MB_DEFBUTTON2) = IDYES;
    end;
  end;
end;

function InitializeSetup(): Boolean;
begin
  Result := True;
end;
