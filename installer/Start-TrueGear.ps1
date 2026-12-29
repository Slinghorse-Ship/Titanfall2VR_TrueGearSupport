param(
    [string]$Installer,
    [string]$BaseManifest,
    [switch]$ControllerHaptics = $true,
    [switch]$NoControllerHaptics,
    [string]$Titanfall2Path,
    [switch]$PrepareOnly
)
$ErrorActionPreference = 'Stop'
if ($NoControllerHaptics -and $PSBoundParameters.ContainsKey('ControllerHaptics') -and $ControllerHaptics) {
    throw 'Choose either -ControllerHaptics or -NoControllerHaptics.'
}
$useController = $ControllerHaptics -and !$NoControllerHaptics
$id = 'Titanfall2VR_truegear'
$package = Get-Item -LiteralPath (Join-Path $PSScriptRoot "$id.zip")
$hash = (Get-FileHash -LiteralPath $package.FullName -Algorithm SHA256).Hash.ToLowerInvariant()
if ($hash -ne (Get-Content -LiteralPath "$($package.FullName).sha256" -Raw).Trim()) {
    throw 'Unexpected TrueGear ZIP checksum'
}
if ($BaseManifest) {
    $text = [IO.File]::ReadAllText((Get-Item -LiteralPath $BaseManifest).FullName)
} else {
    $url = 'https://raw.githubusercontent.com/CircuitLord/CircuitLordVRModInstaller/main/manifest-v4.json'
    $text = [Text.Encoding]::UTF8.GetString((Invoke-WebRequest -UseBasicParsing -Uri $url).RawContentStream.ToArray())
}
$list = ConvertFrom-Json -InputObject $text
if ($list.schemaVersion -ne 4 -or $null -eq $list.titanfall2addons) {
    throw 'Unsupported CircuitLord manifest'
}
if ($list.titanfall2addons.id -contains $id) { throw 'TrueGear already listed' }
$list.titanfall2addons = @($list.titanfall2addons) + @([ordered]@{
    id=$id
    name='TrueGear Support'
    author='Slinghorse-Ship'
    version='0.2.3'
    repository='https://github.com/Slinghorse-Ship/Titanfall2VR_TrueGearSupport'
    url=([Uri]::new($package.FullName)).AbsoluteUri
    sha256=$hash
    size=$package.Length
})
$path = Join-Path $PSScriptRoot 'truegear-manifest-v4.json'
[IO.File]::WriteAllText($path, ($list | ConvertTo-Json -Depth 80), [Text.UTF8Encoding]::new($false))
function Get-VerifiedControllerFolder([string]$GamePath) {
    if ($env:XR_API_LAYER_PATH -or $env:XR_ENABLE_API_LAYERS) {
        throw 'OpenXR layer settings already exist. Use Start-TrueGear.cmd -NoControllerHaptics to keep them.'
    }
    if (!$GamePath -and $env:APPDATA) {
        $config = Join-Path $env:APPDATA 'BigWalkVRInstaller/settings.json'
        if (Test-Path -LiteralPath $config -PathType Leaf) {
            $GamePath = (Get-Content -LiteralPath $config -Raw -Encoding UTF8 | ConvertFrom-Json).Titanfall2Path
        }
    }
    # CircuitLord must still open to install, repair or update the add-on.
    if (!$GamePath) { return }
    $profile = Join-Path $GamePath 'TF2VR'
    $folder = Join-Path $profile 'mods/Titanfall2VR_truegear/openxr'
    if (!(Test-Path -LiteralPath $folder -PathType Container)) { return }
    $folder = (Get-Item -LiteralPath $folder).FullName
    if ($folder.Contains(';')) { throw 'OpenXR layer path contains a separator.' }
    $layers = @(Get-ChildItem -LiteralPath $folder -Filter '*.json' -File -Force)
    if ($layers.Count -ne 1 -or $layers[0].Name -ne 'truegear-openxr.json') {
        throw 'Unexpected OpenXR manifest directory'
    }
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    $archive = [IO.Compression.ZipFile]::OpenRead($package.FullName)
    try {
        foreach ($rel in @('plugins/Titanfall2VR_truegear.dll',
                           'mods/Titanfall2VR_truegear/openxr/TF2VR_QuestHaptics.dll',
                           'mods/Titanfall2VR_truegear/openxr/truegear-openxr.json')) {
            $inputFile = $archive.GetEntry($rel).Open()
            try { $expected = (Get-FileHash -InputStream $inputFile -Algorithm SHA256).Hash }
            finally { $inputFile.Dispose() }
            $installed = Join-Path $profile $rel
            if (!(Test-Path -LiteralPath $installed -PathType Leaf) -or
                (Get-FileHash -LiteralPath $installed -Algorithm SHA256).Hash -ne $expected) { return }
        }
    } finally { $archive.Dispose() }
    return $folder
}
$folder = $null
if ($useController) {
    $folder = Get-VerifiedControllerFolder $Titanfall2Path
    if (!$folder) {
        Write-Warning 'Setup only. Install or update TrueGear in CircuitLord, then close it and reopen Start-TrueGear.cmd before playing.'
    }
}
if ($PrepareOnly) { Write-Output $path; return }
if (!$Installer) {
    $Installer = Join-Path $env:LOCALAPPDATA 'Programs\CircuitLordVRModInstaller\CircuitLordVRModInstaller.exe'
}
$exe = Get-Item -LiteralPath $Installer
$process = New-Object System.Diagnostics.ProcessStartInfo
$process.FileName = $exe.FullName
$process.WorkingDirectory = $exe.DirectoryName
$process.UseShellExecute = $false
$process.EnvironmentVariables['CIRCUITLORD_LOCAL_MANIFEST'] = $path
if ($folder) {
    $process.EnvironmentVariables.Remove('TRUEGEAR_NO_CONTROLLER_HAPTICS')
    $process.EnvironmentVariables['XR_API_LAYER_PATH'] = $folder
    $process.EnvironmentVariables['XR_ENABLE_API_LAYERS'] = 'XR_APILAYER_TF2VR_truegear'
} else {
    # The game launcher strips TF2VR_* variables. Keep the opt-out in this
    # process tree even if an external OpenXR configuration loads our DLL.
    $process.EnvironmentVariables['TRUEGEAR_NO_CONTROLLER_HAPTICS'] = '1'
}
[void][Diagnostics.Process]::Start($process)
