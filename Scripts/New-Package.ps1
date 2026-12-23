<#
.SYNOPSIS
    Gera uma versão do jogo que roda fora do editor.
.DESCRIPTION
    Compila, converte os assets (cook) e monta a pasta final em Builds/. O nome da
    pasta identifica data, commit e configuração, para que um playtest possa ser
    associado ao código exato que foi jogado.
.PARAMETER Configuration
    Development (padrão): inclui console, logs e medição de desempenho.
    Shipping: versão final, sem ferramentas de diagnóstico.
.PARAMETER Map
    Mapas incluídos. Padrão: apenas o GameDefaultMap de Config/DefaultEngine.ini.
.EXAMPLE
    .\Scripts\New-Package.ps1
.EXAMPLE
    .\Scripts\New-Package.ps1 -Configuration Shipping
#>
[CmdletBinding()]
param(
    [ValidateSet('Development', 'Shipping')][string]$Configuration = 'Development',
    [string[]]$Map,
    [string]$EngineRoot
)

Import-Module (Join-Path $PSScriptRoot 'TDG.Common.psm1') -Force
$ErrorActionPreference = 'Stop'

$project = Get-TDGProject
$engine = Resolve-TDGEngine -EngineRoot $EngineRoot -Project $project

if (-not $Map) {
    $line = Select-String -LiteralPath (Join-Path $project.Root 'Config\DefaultEngine.ini') -Pattern '^GameDefaultMap=([^.\s]+)' | Select-Object -First 1
    if (-not $line) { throw 'GameDefaultMap não encontrado em Config/DefaultEngine.ini. Informe -Map.' }
    $Map = @($line.Matches[0].Groups[1].Value)
}

$drive = (Get-Item -LiteralPath $project.Root).PSDrive
if ($drive.Free -lt 10GB) {
    throw ("Só há {0:N1} GB livres em {1}: e o empacotamento pode precisar de 10 GB." -f ($drive.Free / 1GB), $drive.Name)
}

$commit = 'sem-git'
if (Get-Command git -ErrorAction SilentlyContinue) {
    $commit = (& git -C $project.Root rev-parse --short HEAD)
    # Só arquivos versionados: um arquivo solto e não rastreado não entra no pacote por si só.
    if (& git -C $project.Root status --porcelain --untracked-files=no) {
        $commit += '-modificado'
        Write-Warning 'Há mudanças sem commit. O pacote não corresponde exatamente a nenhuma versão do Git.'
    }
}
$output = Join-Path $project.Root ("Builds\{0:yyyyMMdd-HHmm}-{1}-{2}" -f (Get-Date), $commit, $Configuration)

Write-Host "Empacotando $($project.Name) ($Configuration) com: $($Map -join ', ')"
Invoke-TDGTool -FilePath (Join-Path $engine.Root 'Engine\Build\BatchFiles\RunUAT.bat') -Arguments @(
    'BuildCookRun', "-project=$($project.UProject)", '-noP4', '-utf8output', '-platform=Win64',
    "-clientconfig=$Configuration", '-nocompileeditor', '-installed', '-build', '-cook', "-map=$($Map -join '+')",
    '-stage', '-pak', '-prereqs', '-archive', "-archivedirectory=$output")

$exe = Join-Path $output "Windows\$($project.Name).exe"
if (-not (Test-Path -LiteralPath $exe)) { throw "O empacotamento terminou, mas o executável não está em $exe." }

# O registro de playtest lê este arquivo para dizer em qual versão cada percurso foi jogado.
Set-Content -LiteralPath (Join-Path $output "Windows\$($project.Name)\versao.txt") -Value $commit -Encoding ASCII

$size = (Get-ChildItem -LiteralPath $output -Recurse -File | Measure-Object Length -Sum).Sum / 1MB
Write-Host ("Pacote pronto ({0:N0} MB): {1}" -f $size, $exe) -ForegroundColor Green
