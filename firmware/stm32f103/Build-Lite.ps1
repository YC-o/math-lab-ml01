# Build only. No device access. Select the installed, size-limited Lite tools
# per invocation, without changing the user's MDK configuration.
param([string]$Keil = 'D:\keil5')
$ErrorActionPreference = 'Stop'
$bin = Join-Path $Keil 'ARM\ARMCC\bin'
function Invoke-LiteTool([string]$Tool, [string[]]$Arguments) {
    & (Join-Path $bin "$Tool.exe") '--tool_variant=mdk_lite' @Arguments
    if ($LASTEXITCODE -ne 0) { throw "$Tool failed ($LASTEXITCODE)" }
}
Push-Location $PSScriptRoot
try {
    if (!(Test-Path .\ML01-v03.uvprojx)) { & .\Prepare.ps1 }
    [xml]$project = Get-Content .\ML01-v03.uvprojx -Raw -Encoding UTF8
    if (!$project.SelectSingleNode("//File[FileName='RelationAnalyzer.c']")) {
        & .\Prepare.ps1
        [xml]$project = Get-Content .\ML01-v03.uvprojx -Raw -Encoding UTF8
    }
    $outDir = 'Objects\Lite-' + (Get-Date -Format 'yyyyMMdd-HHmmss-fff')
    $null = New-Item -ItemType Directory -Path $outDir
    $objects = @()
    foreach ($entry in $project.Project.Targets.Target.Groups.Group.Files.File) {
        $src = $entry.FilePath
        if ($entry.FileType -notin '1','2') { continue }
        $obj = Join-Path $outDir ([IO.Path]::GetFileNameWithoutExtension($src) + '.o')
        $objects += $obj
        $flags = @('--cpu=Cortex-M3','-g','-o',$obj,$src)
        if ($entry.FileType -eq '2') {
            Invoke-LiteTool armasm $flags
        } else {
            Invoke-LiteTool armcc ($flags + @('-c','--c99','-O2','--split_sections',
              '-DSTM32F10X_MD','-DUSE_STDPERIPH_DRIVER','-IStart','-ILibrary','-IUser','-ISystem','-IHardware'))
        }
    }
    $base = Join-Path $outDir 'ML01'
    Invoke-LiteTool armlink (@('--cpu=Cortex-M3','--scatter=System\ML01.sct','--map',
       '--info=sizes,totals','--symbols',"--list=$base.map",'-o',"$base.axf") + $objects)
    Invoke-LiteTool fromelf @('--i32combined',"--output=$base.hex","$base.axf")
    Get-Content "$base.map" | Select-String 'Total (RO |RW |ROM )|Program Size:'
    Get-FileHash "$base.hex" | Format-List Path,Hash
} finally { Pop-Location }
