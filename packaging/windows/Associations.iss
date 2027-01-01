; Offer QtGo in Open With. Leave the player's default application alone.
[Registry]
Root: HKCU; Subkey: "Software\Classes\.sgf\OpenWithProgids"; ValueType: string; ValueName: "QtGo.SGF"; ValueData: ""; Flags: uninsdeletevalue
Root: HKCU; Subkey: "Software\Classes\QtGo.SGF"; ValueType: string; ValueData: "Smart Game Format"; Flags: uninsdeletekey
Root: HKCU; Subkey: "Software\Classes\QtGo.SGF\DefaultIcon"; ValueType: string; ValueData: """{app}\bin\qtgo.exe"",0"
Root: HKCU; Subkey: "Software\Classes\QtGo.SGF\shell\open\command"; ValueType: string; ValueData: """{app}\bin\qtgo.exe"" -- ""%1"""
