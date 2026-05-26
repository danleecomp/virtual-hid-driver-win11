# Build, Install, and Use

Building the driver requires a Visual Studio and WDK toolchain. Installing and using a prebuilt driver package does not.

## Official Links

- Visual Studio downloads: https://visualstudio.microsoft.com/downloads/
- Windows Driver Kit: https://learn.microsoft.com/en-us/windows-hardware/drivers/download-the-wdk
- Windows SDK downloads: https://learn.microsoft.com/en-us/windows/apps/windows-sdk/downloads
- Test-signing drivers: https://learn.microsoft.com/en-us/windows-hardware/drivers/install/test-signing
- TESTSIGNING boot option: https://learn.microsoft.com/en-us/windows-hardware/drivers/install/the-testsigning-boot-configuration-option
- PnPUtil command syntax: https://learn.microsoft.com/en-us/windows-hardware/drivers/devtest/pnputil-command-syntax

## Build Machine Requirements

Install the Visual Studio version supported by the WDK version you are using. In the Visual Studio Installer, select:

- Desktop development with C++
- MSVC x64/x86 build tools
- Windows Driver Kit
- A Windows SDK whose build number matches the WDK build number
- C++ Spectre-mitigated libraries for x64/x86
- C++ ATL with Spectre mitigations for x64/x86
- C++ MFC with Spectre mitigations for x64/x86

The SDK and WDK build numbers must match. For example, a `10.0.28000.x` WDK should be paired with a `10.0.28000.x` SDK. The final QFE number can differ.

## Build

Run from a Developer PowerShell or Developer Command Prompt for the installed Visual Studio version:

```powershell
cd C:\path\to\virtual-hid-driver-win11
msbuild .\virtual-hid-driver-win11.sln /p:Configuration=Debug /p:Platform=x64
```

Driver-only build:

```powershell
msbuild .\driver\VirtualHidDriverWin11.vcxproj /p:Configuration=Debug /p:Platform=x64
```

User client-only build:

```powershell
msbuild .\user\vhidclient.vcxproj /p:Configuration=Debug /p:Platform=x64
```

Locate generated package files:

```powershell
Get-ChildItem -Recurse -File . | Where-Object {
    $_.Name -match 'VirtualHidDriverWin11\.(inf|sys|cat)$' -or
    $_.Name -eq 'test_sender.exe'
} | Select-Object FullName
```

## Test-Signed Installation

Run installation commands from an elevated terminal.

Secure Boot must be disabled before enabling test signing on systems where the
Secure Boot policy blocks TESTSIGNING changes.

Enable test signing and reboot:

```powershell
bcdedit /set testsigning on
shutdown /r /t 0
```

Install the built driver package:

```powershell
pnputil /add-driver "C:\path\to\VirtualHidDriverWin11.inf" /install
```

Verify driver package and device state:

```powershell
pnputil /enum-drivers | Select-String -Context 0,8 "virtual-hid-driver-win11|VirtualHidDriverWin11"
```

```powershell
Get-PnpDevice | Where-Object {
    $_.InstanceId -like 'ROOT\VIRTUALHIDDRIVERWIN11*' -or
    $_.FriendlyName -like '*virtual-hid-driver-win11*'
} | Format-Table Status,Class,FriendlyName,InstanceId -AutoSize
```

Disable test signing when it is no longer needed:

```powershell
bcdedit /set testsigning off
shutdown /r /t 0
```

## Installing a Prebuilt Package

A computer that only installs and uses a prebuilt driver package does not need Visual Studio, the Windows SDK, or the WDK.

It needs:

- The built driver package: `.inf`, `.sys`, and `.cat`
- Administrator rights
- Secure Boot disabled if it blocks TESTSIGNING changes
- Test-signing enabled for test-signed builds, or a production Microsoft-signed package
- The test certificate installed if the package was signed with a private test certificate

Enable test signing:

```powershell
bcdedit /set testsigning on
shutdown /r /t 0
```

Install the prebuilt package:

```powershell
pnputil /add-driver "C:\path\to\VirtualHidDriverWin11.inf" /install
```

## Test Client Usage

Version query:

```powershell
& "C:\path\to\test_sender.exe"
```

Release all keys:

```powershell
& "C:\path\to\test_sender.exe" --release-all
```

Tap `a`:

```powershell
& "C:\path\to\test_sender.exe" --tap 0x04
```

Tap `w`:

```powershell
& "C:\path\to\test_sender.exe" --tap 0x1A
```

Tap `d`:

```powershell
& "C:\path\to\test_sender.exe" --tap 0x07
```

Hold and release `w`:

```powershell
& "C:\path\to\test_sender.exe" --down 0x1A
Start-Sleep -Milliseconds 300
& "C:\path\to\test_sender.exe" --up 0x1A
```

## Uninstall

Find the installed device:

```powershell
Get-PnpDevice | Where-Object {
    $_.InstanceId -like 'ROOT\VIRTUALHIDDRIVERWIN11*' -or
    $_.FriendlyName -like '*virtual-hid-driver-win11*'
} | Format-Table Status,Class,FriendlyName,InstanceId -AutoSize
```

Remove the device instance:

```powershell
pnputil /remove-device "ROOT\VIRTUALHIDDRIVERWIN11\0000"
```

Find the published INF name:

```powershell
pnputil /enum-drivers | Select-String -Context 0,8 "virtual-hid-driver-win11|VirtualHidDriverWin11"
```

Delete the driver package:

```powershell
pnputil /delete-driver oemXX.inf /uninstall /force
```

## Production Distribution

Test-signed builds are for development and test machines. A driver intended for normal user machines should be distributed as a Microsoft-signed driver package. Without production signing, users generally need test-signing mode enabled to load the driver.
