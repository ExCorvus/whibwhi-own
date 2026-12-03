param([string[]]$A, [int]$Words = 16)
$o = 'C:\Users\<user>\AppData\Local\Temp\opencode\ui_objects_1348.txt'
foreach ($a in $A) {
  $l = (Select-String -Path $o -Pattern "(object|memory) \d+ at $a " | Select-Object -First 1).Line
  if (-not $l) { "$a : not looked at"; continue }
  $i = $l.IndexOf('):'); $h = $l.Substring(8, $i - 6); $w = $l.Substring($i + 2).Trim() -split ' '
  $h -replace ': \d+ words',''
  $n = [Math]::Min($Words, $w.Count); $line = ''
  for ($k = 0; $k -lt $n; $k++) { $line += ("+{0:x2} {1}  " -f ($k*8), ($w[$k] -replace '^0x','')) ; if (($k % 4) -eq 3) { "   $line"; $line = '' } }
  if ($line) { "   $line" }
}
