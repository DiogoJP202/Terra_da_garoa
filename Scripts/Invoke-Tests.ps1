<#
.SYNOPSIS
    Executa os testes automatizados do projeto sem abrir a interface do editor.
.DESCRIPTION
    Falha se algum teste falhar, se nenhum teste corresponder ao filtro ou se o
    editor terminar sem gerar relatório. O relatório e o log ficam em
    Saved/Automation/.
.PARAMETER Filter
    Prefixo do nome dos testes. Padrão: todos os testes do projeto.
.PARAMETER ExtraArguments
    Opções a mais para o editor, para os testes que aceitam ajustes.
.EXAMPLE
    .\Scripts\Invoke-Tests.ps1
.EXAMPLE
    .\Scripts\Invoke-Tests.ps1 -Filter TerraDaGaroa.Smoke
.EXAMPLE
    .\Scripts\Invoke-Tests.ps1 -Filter TDGLong.Creature.WinRate -ExtraArguments '-TDGGait=1 -TDGCount=20'
#>
[CmdletBinding()]
param(
    [string]$Filter = 'TerraDaGaroa',
    [string]$ExtraArguments,
    [int]$TimeoutSeconds = 600,
    [string]$EngineRoot
)

Import-Module (Join-Path $PSScriptRoot 'TDG.Common.psm1') -Force
$ErrorActionPreference = 'Stop'

$project = Get-TDGProject
$engine = Resolve-TDGEngine -EngineRoot $EngineRoot -Project $project

$report = Join-Path $project.Root ("Saved\Automation\{0:yyyyMMdd-HHmmss}-{1}" -f (Get-Date), $PID)
New-Item -ItemType Directory -Force -Path $report | Out-Null
$log = Join-Path $report 'editor.log'

# String única: a Unreal exige aspas só em volta do valor de cada opção.
$arguments = "`"$($project.UProject)`" -ExecCmds=`"Automation RunTests $Filter;Quit`" " +
    "-TestExit=`"Automation Test Queue Empty`" -ReportExportPath=`"$report`" -abslog=`"$log`" " +
    '-unattended -nopause -nosplash -nosound -nullrhi ' +
    # Passo fixo de 1/60 s: o resultado não depende da velocidade do computador, e um
    # percurso de 60 s no jogo termina em poucos segundos.
    "-UseFixedTimeStep -FPS=60 $ExtraArguments"

Write-Host "Executando testes '$Filter'..."
$process = Start-Process -FilePath (Join-Path $engine.Root 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe') -ArgumentList $arguments -PassThru -WindowStyle Hidden
$null = $process.Handle   # sem isto, o Windows PowerShell 5.1 perde o ExitCode

# WaitForExit em vez de Start-Process -Wait: o -Wait esperaria também processos
# auxiliares da Unreal que continuam vivos depois que o editor termina.
if (-not $process.WaitForExit($TimeoutSeconds * 1000)) {
    $process.Kill()
    throw "Tempo limite de $TimeoutSeconds s excedido. Log: $log"
}

$index = Join-Path $report 'index.json'
if (-not (Test-Path -LiteralPath $index)) {
    throw "Nenhum relatório foi gerado (código $($process.ExitCode)). Confira se o filtro '$Filter' corresponde a algum teste. Log: $log"
}

$data = Get-Content -LiteralPath $index -Raw -Encoding UTF8 | ConvertFrom-Json
$tests = @($data.tests)
if ($tests.Count -eq 0) { throw "Nenhum teste corresponde ao filtro '$Filter'. Log: $log" }

$tests | Select-Object @{ n = 'Teste'; e = { $_.fullTestPath } }, @{ n = 'Estado'; e = { $_.state } } |
    Format-Table -AutoSize | Out-Host

$notPassed = @($tests | Where-Object { $_.state -ne 'Success' })
foreach ($test in $notPassed) {
    foreach ($entry in @($test.entries)) { Write-Host "  [$($test.fullTestPath)] $($entry.event.message)" -ForegroundColor Red }
}
if ($notPassed.Count -gt 0) { throw "$($notPassed.Count) de $($tests.Count) teste(s) não passaram. Relatório: $report" }

Write-Host "$($tests.Count) teste(s) executado(s), todos passaram." -ForegroundColor Green
