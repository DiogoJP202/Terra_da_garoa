<#
.SYNOPSIS
    Abre o projeto no Unreal Editor.
.EXAMPLE
    .\Scripts\Open-Editor.ps1
#>
[CmdletBinding()]
param([string]$EngineRoot)

Import-Module (Join-Path $PSScriptRoot 'TDG.Common.psm1') -Force
$ErrorActionPreference = 'Stop'

$project = Get-TDGProject
$engine = Resolve-TDGEngine -EngineRoot $EngineRoot -Project $project

if (Test-TDGEditorRunning -Project $project) {
    Write-Host 'O projeto já está aberto no Unreal Editor.'
    return
}
if (-not (Test-Path -LiteralPath (Join-Path $project.Root "Binaries\Win64\UnrealEditor-$($project.Name).dll"))) {
    throw 'O projeto ainda não foi compilado neste computador. Execute .\Scripts\Build-Project.ps1 primeiro.'
}

Start-Process -FilePath (Join-Path $engine.Root 'Engine\Binaries\Win64\UnrealEditor.exe') -ArgumentList "`"$($project.UProject)`""
Write-Host "Abrindo $($project.Name) na Unreal $($engine.Version)..."
