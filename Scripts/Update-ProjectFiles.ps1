<#
.SYNOPSIS
    Gera a solution do Visual Studio a partir do .uproject.
.DESCRIPTION
    Execute após clonar o repositório ou ao criar, mover ou remover arquivos C++.
.EXAMPLE
    .\Scripts\Update-ProjectFiles.ps1
#>
[CmdletBinding()]
param([string]$EngineRoot)

Import-Module (Join-Path $PSScriptRoot 'TDG.Common.psm1') -Force
$ErrorActionPreference = 'Stop'

$project = Get-TDGProject
$engine = Resolve-TDGEngine -EngineRoot $EngineRoot -Project $project

Invoke-TDGTool -FilePath (Join-Path $engine.Root 'Engine\Binaries\DotNET\UnrealBuildTool\UnrealBuildTool.exe') -Arguments @(
    '-projectfiles', "-project=$($project.UProject)", '-game', '-rocket', '-progress')

Write-Host "Solution gerada em $($project.Root)" -ForegroundColor Green
