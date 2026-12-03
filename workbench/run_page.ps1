# One page of a whole run: what was said in each stretch of time, by whom, the key moments, and who was silent.
# Reads the run's log only. Lines without a clock are placed between the clock lines around them.
# Usage: run_page.ps1 [-Run <run folder | last>]   -> writes <run folder>\page.txt and prints it.
param([string]$Run = 'last', [double]$Bin = 5)

$root = Join-Path $env:LOCALAPPDATA 'whiwhi\game-tests'
if ($Run -eq 'last') { $Run = (Get-ChildItem $root -Directory -Filter 'run-*' | Sort-Object Name | Select-Object -Last 1).FullName }
$log = Join-Path $Run 'run.err'
if (-not (Test-Path $log)) { throw "no run.err in $Run" }
$lines = [IO.File]::ReadAllLines($log)

$names = @{ 'xcrdapi' = 'storage'; 'xgameruntime' = 'runtime (user, saves)'; 'boot' = 'boot tool'; 'd3d12_xs' = 'graphics';
            'xmem' = 'memory'; 'acphal' = 'sound'; 'xapu' = 'sound'; 'chad' = 'sound'; 'libraries' = 'libraries' }
function Speaker([string]$line) {
    if ($line -match '^\[([^\]]+)\](?: \[([^\]]+)\])?') {
        $a = $Matches[1]; $b = $Matches[2]
        if ($b -and ($a -eq 'd3d12_xs' -or $a -eq 'boot')) { $a = $b }
        $key = $a.ToLower()
        if ($names.ContainsKey($key)) { return $names[$key] }
        return $a
    }
    return 'no name'
}

# Clock lines: said at the moment they name. Lines of the reports written at a fault (which look back) are left out.
$clock = [regex]'(?:([\d.]+) s of the process|pipeline flow\] ([\d.]+) s:|watchdog state (?:changed )?at(?: the start at)? ([\d.]+) s)'
$anchors = New-Object System.Collections.Generic.List[object]
$lastT = -1.0
for ($i = 0; $i -lt $lines.Length; $i++) {
    $l = $lines[$i]
    if ($l.StartsWith('[boot] watchdog, the last') -or $l.StartsWith('[boot]   ') -or $l -match 'last 10 s|the last frames') { continue }
    $m = $clock.Match($l)
    if (-not $m.Success) { continue }
    $v = @($m.Groups[1].Value, $m.Groups[2].Value, $m.Groups[3].Value | Where-Object { $_ })[0]
    $t = [double]::Parse($v, [Globalization.CultureInfo]::InvariantCulture)
    if ($t + 1.5 -lt $lastT) { continue }
    if ($t -lt $lastT) { $t = $lastT }
    $anchors.Add([pscustomobject]@{ line = $i; t = $t }); $lastT = $t
}
if ($anchors.Count -lt 2) { throw 'this log has no clock lines' }

# Time of every line: between the clock lines around it.
$from = New-Object double[] $lines.Length; $to = New-Object double[] $lines.Length
$a = 0
for ($i = 0; $i -lt $lines.Length; $i++) {
    while ($a + 1 -lt $anchors.Count -and $anchors[$a + 1].line -le $i) { $a++ }
    if ($i -lt $anchors[0].line) { $from[$i] = 0; $to[$i] = $anchors[0].t }
    else { $from[$i] = $anchors[$a].t; $to[$i] = if ($a + 1 -lt $anchors.Count) { $anchors[$a + 1].t } else { $anchors[$a].t } }
}
$end = $anchors[$anchors.Count - 1].t
function When([int]$i) { if ($to[$i] - $from[$i] -lt 0.15) { '{0,6:N1} s' -f $from[$i] } else { '{0:N1}-{1:N1} s' -f $from[$i], $to[$i] } }

$out = New-Object System.Collections.Generic.List[string]
$inv = [Globalization.CultureInfo]::InvariantCulture
[Threading.Thread]::CurrentThread.CurrentCulture = $inv
$out.Add("THE WHOLE RUN ON ONE PAGE - $(Split-Path $Run -Leaf)  ($($lines.Length) log lines, clock lines up to $('{0:N1}' -f $end) s)")
$runTxt = Join-Path $Run 'run.txt'
if (Test-Path $runTxt) { $out.Add('  ' + ((Get-Content $runTxt | Where-Object { $_ -match '^(measuring|seconds|elapsed|commit|started)' }) -join '; ')) }

# 1. Key moments.
$out.Add(''); $out.Add('KEY MOMENTS')
$scopes = -1; $firstPicture = $false; $wave = $false; $shownEx = 0
for ($i = 0; $i -lt $lines.Length; $i++) {
    $l = $lines[$i]
    if ($l -match 'watchdog state .*open watch scopes (\d+)') {
        $n = [int]$Matches[1]
        if ($scopes -ge 0 -and ($n -gt 0) -ne ($scopes -gt 0)) { $out.Add("  $(When $i): the program " + $(if ($n -gt 0) { "says 'I am loading' (a watch scope opens)" } else { "ends 'I am loading' (no watch scope open)" })) }
        $scopes = $n
    }
    elseif ($l -match '^\[window\].*-> made') { $out.Add("  $(When $i): the program's window is made") }
    elseif ($l -match 'status entry \d+ written.*\((\d+) requests carried out') { $out.Add("  $(When $i): storage: a batch is reported done ($($Matches[1]) requests so far)") }
    elseif (-not $firstPicture -and $l -match '\[rhythm\].* (\d+) presents' -and [int]$Matches[1] -gt 0) { $firstPicture = $true; $out.Add("  $(When $i): the first pictures are presented") }
    elseif (-not $wave -and $l -match 'pipeline flow\] [\d.]+ s: (\d+) asked' -and [int]$Matches[1] -ge 1000) { $wave = $true; $out.Add("  $(When $i): the first wave of pipeline requests ($($Matches[1]) in a tenth of a second)") }
    elseif ($l -match 'THE PC DEVICE IS LOST') { $out.Add("  $(When $i): THE PC DEVICE IS LOST") }
    elseif ($l -match 'exception (0x[0-9a-f]+)[^(]*(\([^)]*\))?.*?\(instruction (image\+0x[0-9a-f]+)\)' -and $shownEx -lt 6) { $shownEx++; $out.Add("  $(When $i): exception $($Matches[1]) at $($Matches[3]) $($Matches[2])") }
    elseif ($l -match '^\[fault\].*exception' -and $shownEx -lt 6) { $shownEx++; $out.Add("  $(When $i): " + $l.Substring(0, [Math]::Min(120, $l.Length))) }
}

# 2. Stretches.
$out.Add(''); $out.Add("STRETCHES (who said how much; a stretch without any clock line is kept whole)")
$bins = New-Object System.Collections.Generic.List[object]
$cur = $null
function Close-Bin { if ($script:cur) { $script:bins.Add($script:cur); $script:cur = $null } }
$segStart = 0; $segT = 0.0
for ($k = 0; $k -le $anchors.Count; $k++) {
    $segEnd = if ($k -lt $anchors.Count) { $anchors[$k].line } else { $lines.Length }
    $segTo = if ($k -lt $anchors.Count) { $anchors[$k].t } else { $end }
    if ($segEnd -gt $segStart) {
        $long = ($segTo - $segT) -gt $Bin
        if ($long) { Close-Bin }
        if (-not $cur) { $cur = [pscustomobject]@{ t0 = $segT; t1 = $segTo; who = @{}; n = 0; silent = $long } }
        for ($i = $segStart; $i -lt $segEnd; $i++) { $s = Speaker $lines[$i]; $cur.who[$s] = 1 + [int]$cur.who[$s]; $cur.n++ }
        $cur.t1 = $segTo
        if ($long -or ($cur.t1 - $cur.t0) -ge $Bin) { Close-Bin }
    }
    $segStart = $segEnd; $segT = $segTo
}
Close-Bin
foreach ($b in $bins) {
    $who = ($b.who.GetEnumerator() | Sort-Object Value -Descending | Select-Object -First 6 | ForEach-Object { "$($_.Key) $($_.Value)" }) -join ', '
    $mark = if ($b.silent) { "  <- no clock line for $('{0:N0}' -f ($b.t1 - $b.t0)) s" } else { '' }
    $out.Add(('  {0,6:N1} - {1,6:N1} s: {2,5} lines: {3}{4}' -f $b.t0, $b.t1, $b.n, $who, $mark))
}

# 3. The rhythm.
$r = for ($i = 0; $i -lt $lines.Length; $i++) { if ($lines[$i] -match '\[rhythm\] ([\d.]+) s of the process: (\d+) presents.*?(\d+) frame waits, (\d+) ms') { [pscustomobject]@{ t = [double]$Matches[1]; p = [int]$Matches[2]; ms = [int]$Matches[4] } } }
if ($r) {
    $out.Add(''); $out.Add('PICTURES PRESENTED EACH SECOND (and ms the program waited for its frame clock in that second)')
    $row = ''
    foreach ($x in $r) { $row += ('{0:N0}s:{1}({2})  ' -f $x.t, $x.p, $x.ms); if ($row.Length -gt 100) { $out.Add('  ' + $row.TrimEnd()); $row = '' } }
    if ($row) { $out.Add('  ' + $row.TrimEnd()) }
}

# 4. Who was silent for long.
$out.Add(''); $out.Add('LONG SILENCES (a speaker that said nothing for more than 15 s while the run went on)')
$spoke = @{}
for ($i = 0; $i -lt $lines.Length; $i++) { $s = Speaker $lines[$i]; if (-not $spoke.ContainsKey($s)) { $spoke[$s] = New-Object System.Collections.Generic.List[object] }; $spoke[$s].Add(@($from[$i], $to[$i])) }
$sil = foreach ($s in $spoke.Keys) {
    if ($spoke[$s].Count -lt 3) { continue }
    $prev = 0.0; $heard = $false
    foreach ($p in $spoke[$s]) {
        if ($p[0] - $prev -gt 15) { [pscustomobject]@{ who = $s; a = $prev; b = $p[0]; kind = $(if ($heard) { 0 } else { 1 }) } }
        if ($p[1] -gt $prev) { $prev = $p[1] }
        $heard = $true
    }
    if ($end - $prev -gt 15) { [pscustomobject]@{ who = $s; a = $prev; b = $end; kind = 2 } }
}
foreach ($x in ($sil | Where-Object { $_.kind -eq 0 } | Sort-Object { $_.b - $_.a } -Descending | Select-Object -First 8)) { $out.Add(('  {0}: silent in the middle, {1:N1} - {2:N1} s ({3:N0} s)' -f $x.who, $x.a, $x.b, ($x.b - $x.a))) }
$late = @($sil | Where-Object { $_.kind -eq 1 } | Sort-Object b | ForEach-Object { '{0} from {1:N0} s' -f $_.who, $_.b })
if ($late) { $out.Add('  first heard late: ' + ($late -join '; ')) }
$gone = @($sil | Where-Object { $_.kind -eq 2 } | Sort-Object a | ForEach-Object { '{0} after {1:N0} s' -f $_.who, $_.a })
if ($gone) { $out.Add('  not heard again: ' + ($gone -join '; ')) }

$page = Join-Path $Run 'page.txt'
$out | Set-Content -Encoding utf8 $page
$out
