# release.ps1 — одна команда для выпуска новой версии WinCC:
#   1) обновляет номер версии в compiler/wcc.c, ide/WinCC.csproj, setup/WinCC.Setup.csproj
#   2) коммитит и пушит это изменение
#   3) собирает установщик (make-setup.ps1)
#   4) ставит git-тег vX.Y.Z и пушит его
#   5) создаёт релиз на GitHub, заливает WinCCSetup.exe
#
# Использование:
#   setup\release.ps1 1.7.0            — выпустить версию 1.7.0
#   setup\release.ps1 1.7.0 "описание" — то же, с описанием релиза
#   setup\release.ps1                   — поднять последнюю цифру (patch) и выпустить

param(
    [string]$Version,
    [string]$Notes
)

$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot

$wcc_c    = Join-Path $root "compiler\wcc.c"
$ide_csp  = Join-Path $root "ide\WinCC.csproj"
$setup_csp= Join-Path $root "setup\WinCC.Setup.csproj"
$exe_out  = Join-Path $root "WinCCSetup.exe"

# --- Шаг 1: определить новую версию ---
$current = (Select-String -Path $wcc_c -Pattern '#define WCC_VERSION "([0-9]+\.[0-9]+\.[0-9]+)"').Matches[0].Groups[1].Value
Write-Host "Текущая версия: $current"

if (-not $Version) {
    $p = $current.Split('.')
    $Version = "{0}.{1}.{2}" -f $p[0], $p[1], ([int]$p[2] + 1)
    Write-Host "Новая версия (patch+1): $Version"
} else {
    if ($Version -notmatch '^[0-9]+\.[0-9]+\.[0-9]+$') { throw "Неверный формат версии: $Version (нужно X.Y.Z)" }
    Write-Host "Новая версия: $Version"
}

if ($Version -eq $current) { throw "Новая версия совпадает с текущей ($current)" }

$tag = "v$Version"

# тег уже есть?
Set-Location $root
git fetch --tags 2>&1 | Out-Null
$exists = (git tag -l $tag).Trim()
if ($exists) { throw "Тег $tag уже существует" }

# --- Шаг 2: записать новую версию во все три файла ---
Write-Host "1/5 обновляю версию в файлах..."
(Get-Content $wcc_c)     -replace '#define WCC_VERSION "[0-9]+\.[0-9]+\.[0-9]+"', ('#define WCC_VERSION "' + $Version + '"') | Set-Content $wcc_c -Encoding utf8
(Get-Content $ide_csp)   -replace '<Version>[0-9]+\.[0-9]+\.[0-9]+</Version>',    ('<Version>' + $Version + '</Version>')    | Set-Content $ide_csp -Encoding utf8
(Get-Content $setup_csp) -replace '<Version>[0-9]+\.[0-9]+\.[0-9]+</Version>',    ('<Version>' + $Version + '</Version>')    | Set-Content $setup_csp -Encoding utf8

# --- Шаг 3: коммит и пуш ---
Write-Host "2/5 коммит и пуш..."
git add $wcc_c $ide_csp $setup_csp
git commit -m $Version
if ($LASTEXITCODE -ne 0) { throw "git commit не удался" }
git push
if ($LASTEXITCODE -ne 0) { throw "git push не удался" }

# --- Шаг 4: собрать установщик ---
Write-Host "3/5 собираю установщик..."
powershell -ExecutionPolicy Bypass -File (Join-Path $PSScriptRoot "make-setup.ps1")
if ($LASTEXITCODE -ne 0) { throw "сборка установщика не удалась" }

# --- Шаг 5: поставить тег и пушнуть ---
Write-Host "4/5 ставлю тег $tag..."
git tag -a $tag -m $Version
if ($LASTEXITCODE -ne 0) { throw "git tag не удался" }
git push origin $tag
if ($LASTEXITCODE -ne 0) { throw "git push тега не удался" }

# --- Шаг 6: создать релиз на GitHub ---
Write-Host "5/5 создаю релиз $tag на GitHub..."
$body = if ($Notes) { $Notes } else { "WinCC $Version" }
gh release create $tag --repo AkaTorich/WinCC --title "WinCC $Version" --notes $body $exe_out
if ($LASTEXITCODE -ne 0) { throw "gh release create не удался" }

Write-Host ""
Write-Host "Готово: https://github.com/AkaTorich/WinCC/releases/tag/$tag"
