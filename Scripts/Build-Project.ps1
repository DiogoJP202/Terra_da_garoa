<#
.SYNOPSIS
    Compila o projeto.
.PARAMETER Target
    Editor (padrão): módulos usados pelo Unreal Editor.
    Game: executável do jogo. Revela código que só compila dentro do editor.
.EXAMPLE
    .\Scripts\Build-Project.ps1
.EXAMPLE
    .\Scripts\Build-Project.ps1 -Target Game -Configuration Shipping
#>
[CmdletBinding()]
param(
    [ValidateSet('Editor', 'Game')][string]$Target = 'Editor',
    [ValidateSet('DebugGame', 'Development', 'Shipping')][string]$Configuration = 'Development',
    [string]$EngineRoot
)

Import-Module (Join-Path $PSScriptRoot 'TDG.Common.psm1') -Force
$ErrorActionPreference = 'Stop'

$project = Get-TDGProject
$engine = Resolve-TDGEngine -EngineRoot $EngineRoot -Project $project

$targetName = $project.Name
if ($Target -eq 'Editor') {
    if ($Configuration -eq 'Shipping') { throw 'O target Editor não existe em Shipping. Use -Target Game.' }
    if (Test-TDGEditorRunning -Project $project) {
        throw 'O Unreal Editor está aberto com este projeto e mantém as DLLs em uso. Feche o editor ou compile por ele com Ctrl+Alt+F11 (Live Coding).'
    }
    $targetName += 'Editor'
}

Write-Host "Compilando $targetName ($Configuration) com a Unreal $($engine.Version)..."
Invoke-TDGTool -FilePath (Join-Path $engine.Root 'Engine\Build\BatchFiles\Build.bat') -Arguments @(
    $targetName, 'Win64', $Configuration, "-Project=$($project.UProject)", '-WaitMutex', '-NoHotReloadFromIDE')

Write-Host "Compilação concluída: $targetName ($Configuration)" -ForegroundColor Green
