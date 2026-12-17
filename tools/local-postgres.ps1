param(
    [Parameter(Mandatory=$true)][string]$Executable,
    [string]$Root = (Join-Path $env:LOCALAPPDATA 'PhoneBookOOP\pg18'),
    [switch]$Test
)

# Private Windows instance. No services or system PATH changes.
$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'
$Executable = (Resolve-Path -LiteralPath $Executable).Path
New-Item -ItemType Directory -Path $Root -Force | Out-Null
# PostgreSQL's Windows tools need an ASCII path during bootstrap.
$Root = (New-Object -ComObject Scripting.FileSystemObject).GetFolder($Root).ShortPath
$bin = Join-Path $Root 'ucrt64\bin'
$data = Join-Path $Root 'data'
$secret = Join-Path $Root 'password.dpapi'

function Expand-PhoneBookPackage([string]$Name, [string]$Hash) {
    $archive = Join-Path $Root "$Name.pkg.tar.zst"
    if (!(Test-Path -LiteralPath $archive) -or (Get-FileHash -LiteralPath $archive).Hash -ne $Hash) {
        Write-Host "Downloading $Name from MSYS2..."
        $uri = "https://repo.msys2.org/mingw/ucrt64/mingw-w64-ucrt-x86_64-$Name-any.pkg.tar.zst"
        Invoke-WebRequest -UseBasicParsing -Uri $uri -OutFile $archive -TimeoutSec 180
    }
    if ((Get-FileHash -LiteralPath $archive).Hash -ne $Hash) { throw "Invalid checksum for $Name" }
    & "$env:SystemRoot\System32\tar.exe" -xf $archive -C $Root ucrt64
    if ($LASTEXITCODE -ne 0) { throw "Cannot extract $Name" }
}

if (!(Test-Path -LiteralPath "$bin\pg_ctl.exe") -or !(Test-Path -LiteralPath "$bin\libxml2-16.dll")) {
    Expand-PhoneBookPackage 'postgresql-18.7-2' 'C51FF813AF13E57807C9F3F3DAF3CC0620F17CCA03EC20481647B373ADDA0AB5'
    Expand-PhoneBookPackage 'libxml2-2.15.4-3' 'E774C85139C004CE9B4085474D6B3450526C718D2E8C555A87E47ADC11F376B1'
}
$env:PATH = "$bin;$env:PATH"
$env:PGHOST = '127.0.0.1'
$env:PGUSER = 'phonebook'
$env:PGDATABASE = 'postgres'
if (!(Test-Path -LiteralPath "$data\PG_VERSION")) {
    $password = [Guid]::NewGuid().ToString('N')
    ConvertTo-SecureString $password -AsPlainText -Force | ConvertFrom-SecureString |
        Set-Content -LiteralPath $secret -Encoding ASCII
    $initial = Join-Path $Root ([IO.Path]::GetRandomFileName())
    try {
        [IO.File]::WriteAllText($initial, $password)
        & "$bin\initdb.exe" -D $data -L "$Root\ucrt64\share\postgresql" --locale=C --encoding=UTF8 -U $env:PGUSER --auth=scram-sha-256 --pwfile=$initial
        if ($LASTEXITCODE -ne 0) { throw 'PostgreSQL initialization failed' }
    } finally {
        Remove-Item -LiteralPath $initial -ErrorAction SilentlyContinue
    }
}
$secure = Get-Content -LiteralPath $secret | ConvertTo-SecureString
$listener = [Net.Sockets.TcpListener]::new([Net.IPAddress]::Loopback, 0)
$listener.Start()
$env:PGPORT = [string]$listener.LocalEndpoint.Port
$listener.Stop()
$options = "-h 127.0.0.1 -p $env:PGPORT -c shared_buffers=16MB -c max_connections=16"
& "$bin\pg_ctl.exe" -D $data -l "$Root\postgres.log" -o $options -w start
if ($LASTEXITCODE -ne 0) { throw "Could not start PostgreSQL. See $Root\postgres.log" }
try {
    $env:PGPASSWORD = [Net.NetworkCredential]::new('', $secure).Password
    if ($Test) {
        $env:PGDATABASE = 'phonebook_test_' + [Guid]::NewGuid().ToString('N')
        & "$bin\createdb.exe" -w $env:PGDATABASE
        if ($LASTEXITCODE -ne 0) { throw 'Could not create test database' }
    }
    & $Executable --postgres | Out-Host
    $code = $LASTEXITCODE
} finally {
    $env:PGPASSWORD = $null
    & "$bin\pg_ctl.exe" -D $data -m fast -w stop
    if ($LASTEXITCODE -ne 0) { throw 'PostgreSQL shutdown failed' }
}
exit $code
