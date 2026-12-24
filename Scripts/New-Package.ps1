<#
.SYNOPSIS
    Gera uma versão do jogo que roda fora do editor.
.DESCRIPTION
    Compila, converte os assets (cook) e monta a pasta final em Builds/, com um nome
    como TerraDaGaroa-v0.2.0.19-mira:

      v0.2.0   última versão marcada com tag
      .19      commits feitos depois dela; não aparece se a build for a própria versão
      mira     assunto, tirado do nome da branch ou de -Name

    O commit exato fica em versao.txt e no registro de playtest, para associar cada
    partida ao código que foi jogado.
.PARAMETER Configuration
    Development (padrão): inclui console, logs e medição de desempenho.
    Shipping: versão final, sem ferramentas de diagnóstico.
.PARAMETER Name
    Assunto da build, no lugar do nome da branch. Exemplo: laser.
.PARAMETER Map
    Mapas incluídos. Padrão: apenas o GameDefaultMap de Config/DefaultEngine.ini.
.EXAMPLE
    .\Scripts\New-Package.ps1
.EXAMPLE
    .\Scripts\New-Package.ps1 -Name laser
.EXAMPLE
    .\Scripts\New-Package.ps1 -Configuration Shipping
.EXAMPLE
    .\Scripts\New-Package.ps1 -WhatIf
    Mostra o nome que a build teria, sem gerar nada.
#>
[CmdletBinding(SupportsShouldProcess)]
param(
    [ValidateSet('Development', 'Shipping')][string]$Configuration = 'Development',
    [string]$Name,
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
$label = @($project.Name)
if (Get-Command git -ErrorAction SilentlyContinue) {
    $commit = (& git -C $project.Root rev-parse --short HEAD)
    # Sem nenhuma tag, --always devolve só o commit.
    $version = (& git -C $project.Root describe --tags --long --always)
    if ($version -match '^(?<tag>.+)-(?<after>\d+)-g[0-9a-f]+$') {
        $label += if ($Matches.after -eq '0') { $Matches.tag } else { "$($Matches.tag).$($Matches.after)" }
    }
    else { $label += $commit }

    if (-not $Name) {
        $branch = (& git -C $project.Root branch --show-current)
        if ($branch -and $branch -ne 'main') { $Name = ($branch -split '/')[-1] }
    }
}
else { $label += $commit }

if ($Name) {
    # Letras sem acento e hífens, porque o nome vira caminho de arquivo: "Câmera fixa" fica camera-fixa.
    $plain = $Name.Normalize([Text.NormalizationForm]::FormD) -replace '\p{Mn}', '' -replace '[^A-Za-z0-9.]+', '-'
    $label += $plain.Trim('-', '.').ToLowerInvariant()
}
if ($Configuration -ne 'Development') { $label += $Configuration.ToLowerInvariant() }

# Só arquivos versionados: um arquivo solto e não rastreado não entra no pacote por si só.
if ($commit -ne 'sem-git' -and (& git -C $project.Root status --porcelain --untracked-files=no)) {
    $commit += '-modificado'
    $label += 'modificado-{0:HHmm}' -f (Get-Date) # O mesmo commit pode ter vários pacotes assim.
    Write-Warning 'Há mudanças sem commit. O pacote não corresponde exatamente a nenhuma versão do Git.'
}
$output = Join-Path $project.Root "Builds\$($label -join '-')"

# Gerar por cima apagaria ou misturaria os registros de quem já jogou esta build.
$exe = Join-Path $output "Windows\$($project.Name).exe"
if (Test-Path -LiteralPath $exe) {
    throw "Esta build já existe: $exe. Jogue essa, ou use -Name para gerar outra com um nome diferente."
}
if (-not $PSCmdlet.ShouldProcess($output, 'Gerar o pacote')) { return }

Write-Host "Empacotando $($project.Name) ($Configuration) com: $($Map -join ', ')"
Invoke-TDGTool -FilePath (Join-Path $engine.Root 'Engine\Build\BatchFiles\RunUAT.bat') -Arguments @(
    'BuildCookRun', "-project=$($project.UProject)", '-noP4', '-utf8output', '-platform=Win64',
    "-clientconfig=$Configuration", '-nocompileeditor', '-installed', '-build', '-cook', "-map=$($Map -join '+')",
    '-stage', '-pak', '-prereqs', '-archive', "-archivedirectory=$output")

if (-not (Test-Path -LiteralPath $exe)) { throw "O empacotamento terminou, mas o executável não está em $exe." }

# O registro de playtest lê este arquivo para dizer em qual versão cada percurso foi jogado.
Set-Content -LiteralPath (Join-Path $output "Windows\$($project.Name)\versao.txt") -Value $commit -Encoding ASCII

$size = (Get-ChildItem -LiteralPath $output -Recurse -File | Measure-Object Length -Sum).Sum / 1MB
Write-Host ("Pacote pronto ({0:N0} MB): {1}" -f $size, $exe) -ForegroundColor Green
