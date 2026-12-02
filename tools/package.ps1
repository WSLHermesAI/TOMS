<#
.SYNOPSIS
  Packages a finished build into a folder (and a zip) you can hand out.
    -Target windows : Build\dist\TOMS-windows\  toms_game.exe + assets\ + the MSVC runtime DLLs.
                      Copy the folder anywhere and double-click toms_game.exe.
    -Target web     : Build\dist\TOMS-web\      index.html + toms_game.js/.wasm/.data (+ server MIME config).
                      Copy the folder's files to any web server.
  Called by tools\release_windows.cmd / tools\release_web.cmd after the build.
#>
param([Parameter(Mandatory = $true)][ValidateSet('windows', 'web')][string]$Target)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$dist = Join-Path $root 'Build\dist'
New-Item -ItemType Directory -Force $dist | Out-Null

function Reset-Dir([string]$path) {
    if (Test-Path $path) { Remove-Item -LiteralPath $path -Recurse -Force }
    New-Item -ItemType Directory -Force $path | Out-Null
}
function Zip-Dir([string]$dir, [string]$zip) {
    if (Test-Path $zip) { Remove-Item -LiteralPath $zip -Force }
    Compress-Archive -Path (Join-Path $dir '*') -DestinationPath $zip
}

if ($Target -eq 'windows') {
    $bin = Join-Path $root 'Build\windows-shipping\bin'
    $exe = Join-Path $bin 'toms_game.exe'
    if (-not (Test-Path $exe)) { throw "No $exe. Build first: tools\build.cmd windows-shipping" }
    $out = Join-Path $dist 'TOMS-windows'
    Reset-Dir $out

    Copy-Item $exe $out
    # The game reads <exe dir>\assets\media and its sibling assets\data.
    New-Item -ItemType Directory -Force (Join-Path $out 'assets') | Out-Null
    Copy-Item (Join-Path $root 'assets\media') (Join-Path $out 'assets\media') -Recurse
    Copy-Item (Join-Path $root 'assets\data')  (Join-Path $out 'assets\data')  -Recurse

    # The MSVC C++ runtime (msvcp140, vcruntime140, ...) next to the exe ("app-local"), so the game
    # also starts on PCs without the Visual C++ Redistributable.
    $vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
    $vs = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    $crt = Get-ChildItem (Join-Path $vs 'VC\Redist\MSVC') -Directory -ErrorAction SilentlyContinue |
        Sort-Object Name -Descending |
        ForEach-Object { Get-ChildItem (Join-Path $_.FullName 'x64') -Directory -Filter 'Microsoft.VC*.CRT' -ErrorAction SilentlyContinue } |
        Select-Object -First 1
    if ($crt) {
        Copy-Item (Join-Path $crt.FullName '*.dll') $out
        Write-Host "[toms] MSVC runtime from $($crt.FullName)"
    } else {
        Write-Warning "MSVC runtime DLLs not found under $vs\VC\Redist; players may need the 'Visual C++ Redistributable (x64)'."
    }

    @"
Tower of the Sorcerer (TOMS) - Windows

Run:   double-click toms_game.exe
Needs: 64-bit Windows 10/11 with a Direct3D 11 capable GPU (any PC from the last ten years).
Saves: the "save" folder next to toms_game.exe.  Log: log\toms.log next to toms_game.exe (with log\perf_dumps).
Keys:  arrows/WASD or click a tile to move, Enter interact/attack, I inventory, B store, Tab stage select, Esc menu.
Keep the "assets" folder next to toms_game.exe.
"@ | Set-Content -Encoding UTF8 (Join-Path $out 'README.txt')

    Zip-Dir $out (Join-Path $dist 'TOMS-windows.zip')
}
else {
    $bin = Join-Path $root 'Build\web-release-windows\bin'
    foreach ($f in 'toms_game.html', 'toms_game.js', 'toms_game.wasm', 'toms_game.data') {
        if (-not (Test-Path (Join-Path $bin $f))) { throw "No $bin\$f. Build first: tools\build_web.cmd release" }
    }
    $out = Join-Path $dist 'TOMS-web'
    Reset-Dir $out

    # Version-stamped file names: toms_game.<stamp>.js/.wasm/.data. Web hosts and browsers cache
    # files (GitHub Pages ~10 minutes); with fixed names a returning player could get a new page with
    # an old .data file and a black screen. A new stamp is a new URL, so that cannot happen. Only
    # index.html keeps its name (it is the entry point, and it is small).
    $sha = (& git -C $root rev-parse --short HEAD 2>$null)
    if (-not $sha) { $sha = 'nogit' }
    $stamp = "$sha-$(Get-Date -Format 'yyyyMMddHHmmss')"

    # Rewrite exactly the URLs the loader fetches, and fail loudly if Emscripten ever changes them.
    # The package key "bin/toms_game.data" inside the .js must NOT change: it names the files
    # inside the .data bundle, not a URL.
    function Replace-Once([string]$text, [string]$old, [string]$new, [string]$what) {
        $n = ([regex]::Matches($text, [regex]::Escape($old))).Count
        if ($n -ne 1) { throw "Versioning: expected '$old' exactly once in $what, found $n. The Emscripten output format changed; update tools\package.ps1." }
        return $text.Replace($old, $new)
    }
    $utf8 = New-Object Text.UTF8Encoding $false
    # One build (single-threaded or multithreaded) -> its stamped .js/.wasm/.data in $out.
    function Copy-WebBuild([string]$from, [string]$prefix) {
        $j = "$prefix.$stamp.js"; $w = "$prefix.$stamp.wasm"; $d = "$prefix.$stamp.data"
        $t = [IO.File]::ReadAllText((Join-Path $from 'toms_game.js'))
        $t = Replace-Once $t 'REMOTE_PACKAGE_BASE="toms_game.data"' "REMOTE_PACKAGE_BASE=`"$d`"" "$from\toms_game.js"
        $t = Replace-Once $t 'locateFile("toms_game.wasm")' "locateFile(`"$w`")" "$from\toms_game.js"
        [IO.File]::WriteAllText((Join-Path $out $j), $t, $utf8)
        Copy-Item (Join-Path $from 'toms_game.wasm') (Join-Path $out $w)
        Copy-Item (Join-Path $from 'toms_game.data') (Join-Path $out $d)
        return $j
    }
    $js = Copy-WebBuild $bin 'toms_game'
    $html = [IO.File]::ReadAllText((Join-Path $bin 'toms_game.html'))
    # The files downloaded when the game first needs them (docs\engine\26_WEB_DOWNLOAD_ON_DEMAND.md): bin\assets\, fetched as
    # assets/<path>?h=<md5>, and their list (also inside the .data). Both builds read the same list: checked below.
    $webFiles = Join-Path $bin 'web_files.json'
    if (-not (Test-Path $webFiles) -or -not (Test-Path (Join-Path $bin 'assets'))) { throw "No $bin\web_files.json or $bin\assets. Build first: tools\build_web.cmd release" }
    Copy-Item (Join-Path $bin 'assets') (Join-Path $out 'assets') -Recurse
    Copy-Item $webFiles (Join-Path $out 'web_files.json')

    # The multithreaded build (tools\build_web.cmd mt), when it has been built: the page loads it on
    # a cross-origin-isolated page and the single-threaded one otherwise; coi-serviceworker.js makes
    # hosts that cannot send the COOP/COEP headers (GitHub Pages) isolated. docs\engine\02_THREADS.md.
    $binMt = Join-Path $root 'Build\web-release-mt-windows\bin'
    $haveMt = @('toms_game.js', 'toms_game.wasm', 'toms_game.data' | Where-Object { -not (Test-Path (Join-Path $binMt $_)) }).Count -eq 0
    if ($haveMt) {
        $mtFiles = Join-Path $binMt 'web_files.json'
        if (-not (Test-Path $mtFiles) -or ([IO.File]::ReadAllText($mtFiles) -ne [IO.File]::ReadAllText($webFiles))) {
            throw "The multithreaded build's web_files.json differs from the single-threaded one's: build both again (tools\build_web.cmd release, then mt)"
        }
        $jsMt = Copy-WebBuild $binMt 'toms_game_mt'
        Copy-Item (Join-Path $root 'src\game\web\coi-serviceworker.js') (Join-Path $out 'coi-serviceworker.js')
        $head = '<script>window.tomsNoThreads=/[?&]nothreads\b/.test(location.search);' +
                'window.coi=window.tomsNoThreads?{shouldRegister:function(){return false}}:{quiet:true}</script>' +
                '<script src=coi-serviceworker.js></script>'
        $loader = '<script>(function(){var mt=!window.tomsNoThreads&&self.crossOriginIsolated===true&&typeof SharedArrayBuffer!=="undefined";' +
                  'window.tomsThreaded=mt;' +
                  # First visit on a host without the headers: coi-serviceworker is about to reload the
                  # page (isolated); do not start downloading the single-threaded build meanwhile.
                  'var soon=!mt&&!window.tomsNoThreads&&window.isSecureContext&&"serviceWorker" in navigator&&!navigator.serviceWorker.controller;' +
                  "function go(){var s=document.createElement('script');s.async=true;s.src=mt?'$jsMt':'$js';document.body.appendChild(s)}" +
                  'setTimeout(go,soon?4000:0)})()</script>'
        $html = Replace-Once $html '<head>' "<head>$head" 'toms_game.html'
        $html = Replace-Once $html '<script async src=toms_game.js></script>' $loader 'toms_game.html'
        Write-Host "[toms] web: single-threaded + multithreaded builds, page picks one ($binMt)"
    } else {
        $html = Replace-Once $html 'src=toms_game.js' "src=$js" 'toms_game.html'
        Write-Host "[toms] web: single-threaded build only (no $binMt; build it with tools\build_web.cmd mt)"
    }
    [IO.File]::WriteAllText((Join-Path $out 'index.html'), $html, $utf8)
    Set-Content -Encoding ASCII (Join-Path $out 'version.txt') $stamp
    # The title's version number (tools\bump_version.ps1), also readable on the site as version.json.
    $versionJson = Join-Path $root 'assets\data\version.json'
    if (Test-Path $versionJson) { Copy-Item $versionJson (Join-Path $out 'version.json') }
    Write-Host "[toms] web version stamp: $stamp"

    # Servers must send .wasm as application/wasm. Most do already; these cover Apache and IIS.
    @"
AddType application/wasm .wasm
AddType application/octet-stream .data
"@ | Set-Content -Encoding ASCII (Join-Path $out '.htaccess')
    @"
<?xml version="1.0" encoding="utf-8"?>
<configuration>
  <system.webServer>
    <staticContent>
      <remove fileExtension=".wasm" />
      <mimeMap fileExtension=".wasm" mimeType="application/wasm" />
      <remove fileExtension=".data" />
      <mimeMap fileExtension=".data" mimeType="application/octet-stream" />
    </staticContent>
  </system.webServer>
</configuration>
"@ | Set-Content -Encoding UTF8 (Join-Path $out 'web.config')
    @"
Tower of the Sorcerer (TOMS) - web version

Put every file of this folder into one folder on a web server (any static host: nginx, Apache,
IIS, GitHub Pages, Netlify, an S3 bucket, ...) and open that folder's URL (index.html).

- It must be served over http(s). Opening index.html from the disk (file://) does not work.
- .wasm must be served as "application/wasm" (most servers do; .htaccess / web.config set it for
  Apache / IIS).
- File names carry a version stamp (see version.txt), so browsers and caches never mix an old
  .data with a new page. When uploading a new version over an old one, keep the previous
  toms_game.<stamp>.* files for a while: a page cached for a few minutes still points at them.
  (tools\publish_pages.ps1 does this for GitHub Pages.)
- Saves are stored in the browser (IndexedDB) of each player.
- Local test: tools\serve_web.cmd in the source tree, or  python -m http.server 8099  in this folder.
"@ | Set-Content -Encoding UTF8 (Join-Path $out 'README.txt')

    Zip-Dir $out (Join-Path $dist 'TOMS-web.zip')
}

$size = (Get-ChildItem $out -Recurse -File | Measure-Object Length -Sum).Sum
Write-Host ("[toms] packaged: {0}  ({1:N1} MB)" -f $out, ($size / 1MB))
Write-Host ("[toms] zip:      {0}" -f (Join-Path $dist ("TOMS-$Target.zip")))
