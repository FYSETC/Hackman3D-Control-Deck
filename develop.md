# Develop

## Run the desktop application from source

```powershell
cd software
py -m venv .venv
Set-ExecutionPolicy -ExecutionPolicy Bypass -Scope Process
.venv\Scripts\activate
python -m pip install -e .
hackman3d-control-deck
```

## Compile firmware with Arduino IDE 2.3.10

1. Board Manager install: Arduino AVR Boards
2. Open: `firmware/HackMan3DControlDeck/HackMan3DControlDeck.ino`
3. Board choice: Arduino Leonardo (Uses the same setup for Pro Micro 5V/16MHz)
4. Choose COM port → Verify/Compile or Upload

## Build Windows desktop applications

To build a Windows desktop application, install Inno Setup, run the following commands in PowerShell:

```powershell
cd Hackman3D-Control-Deck\software
Set-ExecutionPolicy -ExecutionPolicy Bypass -Scope Process
.\build_windows.ps1
```

The path to the built program is `Hackman3D-Control-Deck\software\dist\HackMan3D Control Deck`.
