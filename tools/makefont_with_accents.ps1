# Like makefont.exe -h Size -a 2 -e 3F, but with rows for the accents of
# capitals: makefont's cells are only as high as the font size, which cuts them
# off. The font claims a larger em here, so the same letters fill less of a cell
# of Size + Above pixels.
param(
    [string]$MakeFont,
    [string]$Font,
    [int]$Size,
    [int]$Above,
    [string]$Name,
    [string]$Characters,
    [string]$Output
)

$ErrorActionPreference = 'Stop'

function Read-Number([byte[]]$Bytes, [int]$Offset, [int]$Count) {
    $number = 0
    for ($i = 0; $i -lt $Count; $i++) {
        $number = $number * 256 + $Bytes[$Offset + $i]
    }
    return $number
}

function Find-HeadTable([byte[]]$Bytes) {
    $tableCount = Read-Number $Bytes 4 2
    for ($i = 0; $i -lt $tableCount; $i++) {
        $entry = 12 + 16 * $i
        if ([Text.Encoding]::ASCII.GetString($Bytes, $entry, 4) -eq 'head') {
            return Read-Number $Bytes ($entry + 8) 4
        }
    }
    throw "There is no head table in $Font"
}

$bytes = [IO.File]::ReadAllBytes($Font)
$unitsPerEm = (Find-HeadTable $bytes) + 18
$larger = [int][Math]::Round((Read-Number $bytes $unitsPerEm 2) * ($Size + $Above) / $Size)
$bytes[$unitsPerEm] = $larger -shr 8
$bytes[$unitsPerEm + 1] = $larger -band 0xFF

$tallFont = Join-Path ([IO.Path]::GetTempPath()) "$Name.ttf"
[IO.File]::WriteAllBytes($tallFont, $bytes)
try {
    & $MakeFont -f $tallFont -h ($Size + $Above) -a 2 -e 3F -c $Name $Characters $Output
    exit $LASTEXITCODE
}
finally {
    Remove-Item $tallFont
}
