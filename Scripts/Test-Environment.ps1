<#
.SYNOPSIS
    Diagnóstico somente leitura do ambiente de desenvolvimento.
.DESCRIPTION
    Não instala nem altera nada. Termina com código 1 se faltar algo obrigatório.
.EXAMPLE
    .\Scripts\Test-Environment.ps1
#>
[CmdletBinding()]
param([string]$EngineRoot)

Import-Module (Join-Path $PSScriptRoot 'TDG.Common.psm1') -Force
$ErrorActionPreference = 'Stop'

$results = New-Object System.Collections.Generic.List[object]
function Add-Result([string]$Item, [string]$Status, [string]$Detail) {
    $results.Add([pscustomobject]@{ Item = $Item; Estado = $Status; Detalhe = $Detail })
}

function Test-InRange([version]$Version, [string[]]$Ranges) {
    foreach ($range in $Ranges) {
        $limits = $range -split '-'
        if ($Version -ge [version]$limits[0] -and $Version -le [version]$limits[-1]) { return $true }
    }
    return $false
}

$project = Get-TDGProject
Add-Result 'Projeto' 'OK' "$($project.Name) (Unreal $($project.EngineAssociation))"

# --- Unreal Engine -----------------------------------------------------------
$engine = $null
try {
    $engine = Resolve-TDGEngine -EngineRoot $EngineRoot -Project $project
    $validated = Get-TDGValidatedEngineVersion
    if ($engine.Version -eq $validated) { Add-Result 'Unreal Engine' 'OK' "$($engine.Version) via $($engine.Source)" }
    else { Add-Result 'Unreal Engine' 'AVISO' "$($engine.Version); a equipe valida com $validated" }
}
catch { Add-Result 'Unreal Engine' 'ERRO' $_.Exception.Message }

# --- Compilador e SDK, conforme os requisitos publicados pela própria engine --
if ($engine) {
    $sdk = Get-Content -LiteralPath (Join-Path $engine.Root 'Engine\Config\Windows\Windows_SDK.json') -Raw | ConvertFrom-Json

    $compilers = @()
    $vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
    if (Test-Path -LiteralPath $vswhere) {
        $installs = @(& $vswhere -all -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath)
        foreach ($install in $installs) {
            # A pasta do toolset pode ter número menor que o do compilador real,
            # então a versão vem do cl.exe (19.44.x corresponde ao MSVC 14.44.x).
            foreach ($cl in @(Get-ChildItem -Path (Join-Path $install 'VC\Tools\MSVC\*\bin\Hostx64\x64\cl.exe') -ErrorAction SilentlyContinue)) {
                $file = $cl.VersionInfo
                $compilers += [version]"$($file.FileMajorPart - 5).$($file.FileMinorPart).$($file.FileBuildPart)"
            }
        }
    }
    $good = @($compilers | Where-Object {
        (Test-InRange $_ $sdk.PreferredVisualCppVersions) -and -not (Test-InRange $_ $sdk.BannedVisualCppVersions)
    } | Sort-Object -Descending)
    if ($good.Count -gt 0) { Add-Result 'MSVC' 'OK' "$($good[0])" }
    else { Add-Result 'MSVC' 'ERRO' "Nenhum na faixa $($sdk.PreferredVisualCppVersions -join ', '). Importe o .vsconfig no Visual Studio Installer." }

    $kits = @(Get-ChildItem -Path (Join-Path ${env:ProgramFiles(x86)} 'Windows Kits\10\Include') -Directory -ErrorAction SilentlyContinue |
        Where-Object { $_.Name -match '^10\.' } | ForEach-Object { [version]$_.Name })
    $validKits = @($kits | Where-Object { $_ -ge [version]$sdk.MinVersion -and $_ -le [version]$sdk.MaxVersion })
    if ($kits -contains [version]$sdk.MainVersion) { Add-Result 'Windows SDK' 'OK' $sdk.MainVersion }
    elseif ($validKits.Count -gt 0) { Add-Result 'Windows SDK' 'AVISO' "$($validKits -join ', '); recomendado $($sdk.MainVersion)" }
    else { Add-Result 'Windows SDK' 'ERRO' "Instale o $($sdk.MainVersion)" }
}

# --- Versionamento -----------------------------------------------------------
if (Get-Command git -ErrorAction SilentlyContinue) {
    Add-Result 'Git' 'OK' ((git --version) -replace '^git version ', '')
    $lfs = git lfs version 2>$null
    if (-not $lfs) { Add-Result 'Git LFS' 'ERRO' 'Não instalado. Sem ele, mapas e assets chegam como ponteiros de texto.' }
    elseif (-not (git config --get filter.lfs.process)) { Add-Result 'Git LFS' 'ERRO' "Instalado, mas inativo. Execute 'git lfs install'." }
    else { Add-Result 'Git LFS' 'OK' (($lfs -split ' ')[0]) }
}
else { Add-Result 'Git' 'ERRO' 'Não encontrado no PATH' }

# --- Máquina -----------------------------------------------------------------
$drive = Get-PSDrive -Name $project.Root.Substring(0, 1)
$free = [math]::Round($drive.Free / 1GB, 1)
$status = 'OK'; if ($free -lt 20) { $status = 'AVISO' }
Add-Result 'Espaço livre' $status "$free GB em $($drive.Name):"

# O arquivo mais fundo gerado hoje tem cerca de 140 caracteres além da raiz.
$length = $project.Root.Length
$status = 'OK'; if ($length -gt 90) { $status = 'AVISO' }
Add-Result 'Caminho do projeto' $status "$length caracteres (recomendado: até 90)"

# --- Opcionais ---------------------------------------------------------------
$blender = @(Get-ChildItem -Path (Join-Path $env:ProgramFiles 'Blender Foundation\*\blender.exe') -ErrorAction SilentlyContinue)
if ($blender.Count -gt 0) { Add-Result 'Blender (opcional)' 'OK' $blender[-1].Directory.Name }
else { Add-Result 'Blender (opcional)' 'AUSENTE' 'Só necessário para quem produz modelos' }

$results | Format-Table -AutoSize -Wrap | Out-Host

$errors = @($results | Where-Object { $_.Estado -eq 'ERRO' })
if ($errors.Count -gt 0) {
    Write-Host "$($errors.Count) requisito(s) obrigatório(s) com problema." -ForegroundColor Red
    exit 1
}
Write-Host 'Ambiente pronto para compilar o projeto.' -ForegroundColor Green
exit 0
