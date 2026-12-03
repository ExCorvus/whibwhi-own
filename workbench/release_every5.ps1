# Creates a GitHub release for every 5th commit (the owner's request). A release is a pre-release progress
# snapshot tagged build-<commit count>, on the commit with that count. -From <count>: the commit count GitHub had
# before this push; every multiple of 5 above it up to HEAD gets its release (before 2026-11-27 only HEAD itself was
# checked, so a 5th commit inside a batch was skipped). Pass -Notes <file> for the release body; otherwise a short
# default is used. Skips a tag that already exists. Never writes the owner's real name.
param([string]$Notes = '', [int]$From = -1)
$repo = 'E:\whiwhi'
$gh = 'C:\Program Files\GitHub CLI\gh.exe'
$count = [int](git -C $repo rev-list --count HEAD)
if ($From -lt 0) { $From = $count - 1 }
$made = 0
for ($n = $From + 1; $n -le $count; $n++) {
    if ($n % 5 -ne 0) { continue }
    $tag = "build-{0:D4}" -f $n
    if (git -C $repo tag -l $tag) { "tag $tag already exists - skipping"; continue }
    $commit = (git -C $repo rev-parse --short "HEAD~$($count - $n)")
    git -C $repo tag $tag $commit
    git -C $repo push origin $tag 2>&1 | Out-Null
    if ($Notes -and (Test-Path $Notes)) {
        & $gh release create $tag --title "Build $n" --notes-file $Notes --prerelease 2>&1
    } else {
        & $gh release create $tag --title "Build $n" --notes "Progress snapshot at commit $commit. No picture of the game is drawn yet." --prerelease 2>&1
    }
    "released $tag at $commit"
    $made++
}
if (-not $made) { "commits $($From + 1)..$count hold no new 5th commit - no release" }
