# Windows PowerShell 5.1 or PowerShell 7. No flash or debugger actions.
param([string]$Course)
$ErrorActionPreference = 'Stop'
if (!$Course) {
    $choices = @(Get-ChildItem -LiteralPath 'D:\stm32' -Directory -Filter '5-2*')
    if ($choices.Count -ne 1) { throw 'Please pass -Course with the exact 5-2 project directory.' }
    $Course = $choices[0].FullName
}
$Course = (Resolve-Path -LiteralPath $Course).Path
$project = Join-Path $PSScriptRoot 'ML01-v03.uvprojx'
$template = Join-Path $PSScriptRoot 'ML01.uvprojx'
if (!(Test-Path -LiteralPath $template)) { $template = Join-Path $Course 'Project.uvprojx' }
[xml]$xml = Get-Content -LiteralPath $template -Raw -Encoding UTF8
$target = $xml.Project.Targets.Target
$common = $target.TargetOption.TargetCommonOption
if ($common.Device -ne 'STM32F103C8' -or $xml.SelectNodes('//Target').Count -ne 1) {
    throw 'Expected the STM32F103C8 single-target 5-2 template.'
}
if ($xml.SelectNodes('//RunUserProg1[text()!="0"]|//RunUserProg2[text()!="0"]').Count) {
    throw 'Unexpected custom build command in course template.'
}
$groups = [ordered]@{
    Start = 'startup_stm32f10x_md.s core_cm3.c core_cm3.h system_stm32f10x.c system_stm32f10x.h stm32f10x.h'
    Library = 'misc.c stm32f10x_gpio.c stm32f10x_rcc.c stm32f10x_exti.c'
    System = 'Board.c Board.h'
    Hardware = 'OLED.c OLED.h Encoder.c Encoder.h Key.c Key.h'
    User = 'main.c Config.h App.c App.h FunctionManager.c FunctionManager.h RelationAnalyzer.c RelationAnalyzer.h Graph.c Graph.h MathEngine.c MathEngine.h Screen.c Screen.h stm32f10x_conf.h'
}
$deps = @($groups.Start.Split(' ') | ForEach-Object { "Start\$_" })
$deps += @($groups.Library.Split(' ') | ForEach-Object { "Library\$_" })
$deps += @(Get-ChildItem -LiteralPath (Join-Path $Course 'Library') -Filter '*.h' -File | ForEach-Object { "Library\$($_.Name)" })
$deps += 'User\stm32f10x_conf.h'
foreach ($name in $deps) {
    $src = Join-Path $Course $name
    $dst = Join-Path $PSScriptRoot $name
    if (!(Test-Path -LiteralPath $src -PathType Leaf)) { throw "Missing $src" }
    if (Test-Path -LiteralPath $dst) {
        if ((Get-FileHash -LiteralPath $dst).Hash -ne (Get-FileHash -LiteralPath $src).Hash) {
            throw "Refusing to replace local file: $dst"
        }
    } else {
        [void][IO.Directory]::CreateDirectory((Split-Path -Parent $dst))
        [IO.File]::Copy($src, $dst, $false)
    }
}
if (Test-Path -LiteralPath $project) {
    # Upgrade the v0.3.1 file list in place. Preserve local IDE settings.
    $content = [IO.File]::ReadAllText($project)
    [xml]$existing = $content
    $group = $existing.SelectSingleNode("//Group[GroupName='User']")
    if (!$group) { throw 'No User group in the V0.3 project.' }
    $anchor = $group.SelectSingleNode("Files/File[FileName='FunctionManager.c']")
    if (!$anchor) { throw 'Expected a V0.3 project with FunctionManager.c.' }
    $changed = $false
    foreach ($file in 'RelationAnalyzer.c','RelationAnalyzer.h') {
        if ($group.SelectSingleNode("Files/File[FileName='$file']")) { continue }
        $entry = $anchor.CloneNode($true)
        $entry.FileName = $file
        $entry.FilePath = ".\User\$file"
        if ($file.EndsWith('.h')) { $entry.FileType = '5' }
        [void]$group.Files.AppendChild($entry)
        $changed = $true
    }
    if (!$changed) { Write-Host 'Dependencies verified. Existing project retained.'; return }
    $xml = $existing
} else {
$target.TargetName = 'ML01-v03'
$common.OutputName = 'ML01-v03'
$common.OutputDirectory = '.\Objects\v03\'
$common.ListingPath = '.\Listings\v03\'
$common.CreateHexFile = '1'
$target.TargetOption.Utilities.Flash1.UpdateFlashBeforeDebugging = '0'
$controls = $target.TargetOption.TargetArmAds.Cads.VariousControls
$controls.Define = 'STM32F10X_MD,USE_STDPERIPH_DRIVER'
$controls.IncludePath = '.\Start;.\Library;.\User;.\System;.\Hardware'
$target.TargetOption.TargetArmAds.Cads.Optim = '3'
$groupList = $target.Groups
$groupList.RemoveAll()
foreach ($name in $groups.Keys) {
    $group = $groupList.AppendChild($xml.CreateElement('Group'))
    $group.AppendChild($xml.CreateElement('GroupName')).InnerText = $name
    $files = $group.AppendChild($xml.CreateElement('Files'))
    foreach ($file in $groups[$name].Split(' ')) {
        $entry = $files.AppendChild($xml.CreateElement('File'))
        $type = switch ([IO.Path]::GetExtension($file)) { '.c' {1} '.s' {2} '.h' {5} }
        $entry.AppendChild($xml.CreateElement('FileName')).InnerText = $file
        $entry.AppendChild($xml.CreateElement('FileType')).InnerText = "$type"
        $entry.AppendChild($xml.CreateElement('FilePath')).InnerText = ".\$name\$file"
    }
}
}
# Match the legacy uVision XML parser (UTF-8 without a byte order mark).
$settings = New-Object System.Xml.XmlWriterSettings
$settings.Encoding = [Text.UTF8Encoding]::new($false)
$settings.Indent = $true
foreach ($node in $xml.SelectNodes('//*[not(node())]')) {
    if (!$node.IsEmpty) { $node.InnerText = '' }
}
$writer = [Xml.XmlWriter]::Create($project, $settings)
try { $xml.Save($writer) } finally { $writer.Close() }
Write-Host "Created $project"
