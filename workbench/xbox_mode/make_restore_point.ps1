$out = "C:\Users\<user>\AppData\Local\Temp\opencode\xbox_mode\restore_point.txt"
try {
    $before = @(Get-ComputerRestorePoint -ErrorAction SilentlyContinue).Count
    Checkpoint-Computer -Description "before switching on Xbox mode" -RestorePointType MODIFY_SETTINGS -ErrorAction Stop
    $after = @(Get-ComputerRestorePoint -ErrorAction SilentlyContinue)
    "made: restore points before $before, now $($after.Count); newest: $($after[-1].Description) ($($after[-1].SequenceNumber))" | Set-Content -Encoding utf8 $out
} catch {
    "NOT made: $($_.Exception.Message)" | Set-Content -Encoding utf8 $out
}
