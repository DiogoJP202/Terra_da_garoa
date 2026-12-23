# Funções compartilhadas pelos scripts do projeto.
# Compatível com Windows PowerShell 5.1 e PowerShell 7+.

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

# Versão com que a equipe valida o projeto. Patch diferente gera aviso; versão
# principal diferente da associada no .uproject é erro.
$script:ValidatedEngineVersion = '5.7.4'

function Get-TDGValidatedEngineVersion { $script:ValidatedEngineVersion }

function Get-TDGProject {
    # Localiza o .uproject a partir da pasta Scripts/, sem caminhos fixos.
    $root = Split-Path -Parent $PSScriptRoot
    $found = @(Get-ChildItem -LiteralPath $root -Filter '*.uproject' -File)
    if ($found.Count -ne 1) {
        throw "Esperado exatamente um arquivo .uproject em '$root', encontrado(s): $($found.Count)."
    }
    $descriptor = Get-Content -LiteralPath $found[0].FullName -Raw | ConvertFrom-Json
    [pscustomobject]@{
        Root              = $root
        Name              = $found[0].BaseName
        UProject          = $found[0].FullName
        EngineAssociation = [string]$descriptor.EngineAssociation
    }
}

function Get-TDGEngineInfo {
    # Devolve dados da engine em $Path, ou $null se a pasta não for uma instalação
    # utilizável. Conferir Build.version e o executável evita aceitar restos de
    # instalações antigas que ainda aparecem no registro ou em Program Files.
    param([string]$Path)

    if ([string]::IsNullOrWhiteSpace($Path)) { return $null }
    $versionFile = Join-Path $Path 'Engine\Build\Build.version'
    $editor = Join-Path $Path 'Engine\Binaries\Win64\UnrealEditor.exe'
    if (-not (Test-Path -LiteralPath $versionFile) -or -not (Test-Path -LiteralPath $editor)) { return $null }

    $v = Get-Content -LiteralPath $versionFile -Raw | ConvertFrom-Json
    [pscustomobject]@{
        Root        = (Resolve-Path -LiteralPath $Path).ProviderPath.TrimEnd('\')
        Version     = "$($v.MajorVersion).$($v.MinorVersion).$($v.PatchVersion)"
        Association = "$($v.MajorVersion).$($v.MinorVersion)"
        Source      = ''
    }
}

function Resolve-TDGEngine {
    # Ordem: parâmetro, variável TDG_UE_ROOT, registro do Windows, Epic Launcher.
    # Um caminho informado explicitamente e inválido é erro: cair em outra engine
    # em silêncio esconderia o problema.
    param([string]$EngineRoot, [Parameter(Mandatory)]$Project)

    $wanted = $Project.EngineAssociation
    $explicit = $null
    if ($EngineRoot) { $explicit = @{ Path = $EngineRoot; Source = 'parâmetro -EngineRoot' } }
    elseif ($env:TDG_UE_ROOT) { $explicit = @{ Path = $env:TDG_UE_ROOT; Source = 'variável TDG_UE_ROOT' } }

    if ($explicit) {
        $info = Get-TDGEngineInfo $explicit.Path
        if (-not $info) { throw "$($explicit.Source) aponta para '$($explicit.Path)', que não é uma instalação válida da Unreal Engine." }
        if ($info.Association -ne $wanted) { throw "$($explicit.Source) aponta para a Unreal $($info.Version), mas o projeto usa a $wanted." }
        $info.Source = $explicit.Source
        return $info
    }

    $candidates = New-Object System.Collections.Generic.List[object]
    $builds = Get-ItemProperty -Path 'HKCU:\SOFTWARE\Epic Games\Unreal Engine\Builds' -ErrorAction SilentlyContinue
    if ($builds -and $builds.PSObject.Properties[$wanted]) {
        $candidates.Add(@{ Path = $builds.PSObject.Properties[$wanted].Value; Source = 'registro (HKCU)' })
    }
    $machine = Get-ItemProperty -Path "HKLM:\SOFTWARE\EpicGames\Unreal Engine\$wanted" -ErrorAction SilentlyContinue
    if ($machine -and $machine.PSObject.Properties['InstalledDirectory']) {
        $candidates.Add(@{ Path = $machine.InstalledDirectory; Source = 'registro (HKLM)' })
    }
    $launcher = Join-Path $env:ProgramData 'Epic\UnrealEngineLauncher\LauncherInstalled.dat'
    if (Test-Path -LiteralPath $launcher) {
        $list = (Get-Content -LiteralPath $launcher -Raw | ConvertFrom-Json).InstallationList
        foreach ($item in @($list | Where-Object { $_.AppName -eq "UE_$wanted" })) {
            $candidates.Add(@{ Path = $item.InstallLocation; Source = 'Epic Games Launcher' })
        }
    }

    foreach ($c in $candidates) {
        $info = Get-TDGEngineInfo $c.Path
        if ($info -and $info.Association -eq $wanted) {
            $info.Source = $c.Source
            return $info
        }
    }
    throw "Unreal Engine $wanted não encontrada. Instale pelo Epic Games Launcher ou defina a variável TDG_UE_ROOT com a pasta que contém 'Engine'."
}

function Test-TDGEditorRunning {
    # Verdadeiro se um Unreal Editor estiver aberto com este projeto.
    param([Parameter(Mandatory)]$Project)
    $name = [System.IO.Path]::GetFileName($Project.UProject)
    $running = @(Get-CimInstance Win32_Process -Filter "Name='UnrealEditor.exe'" |
        Where-Object { $_.CommandLine -and $_.CommandLine -like "*$name*" })
    return $running.Count -gt 0
}

function Invoke-TDGTool {
    # Executa um .bat ou .exe mostrando a saída e falha se o código não for zero.
    param([Parameter(Mandatory)][string]$FilePath, [string[]]$Arguments = @())
    if (-not (Test-Path -LiteralPath $FilePath)) { throw "Ferramenta não encontrada: $FilePath" }
    & $FilePath @Arguments | Out-Host
    if ($LASTEXITCODE -ne 0) { throw "$(Split-Path -Leaf $FilePath) terminou com código $LASTEXITCODE." }
}

Export-ModuleMember -Function Get-TDGValidatedEngineVersion, Get-TDGProject, Get-TDGEngineInfo, Resolve-TDGEngine, Test-TDGEditorRunning, Invoke-TDGTool
