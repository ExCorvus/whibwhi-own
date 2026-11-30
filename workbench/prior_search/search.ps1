# Scholarly search for the prior-work check: asks OpenAlex (open index of scholarly works) for each query and
# writes compact lines: topic | query | year | cited | title | venue | doi/id. Nothing else is fetched.
param([string]$Out = (Join-Path $PSScriptRoot 'results.tsv'))
$ErrorActionPreference = 'Continue'
$queries = [ordered]@{
    'A rehosting'      = @('firmware rehosting', 'firmware re-hosting peripheral modeling', 'binary rehosting environment dependencies',
                           'hardware abstraction layer replacement firmware emulation', 'rehosting embedded firmware survey challenges')
    'B compatibility'  = @('library operating system unmodified applications', 'binary compatibility layer foreign operating system applications',
                           'Windows API compatibility layer Wine', 'running unmodified binaries different operating system user-level',
                           'API-level emulation application binary interface compatibility')
    'C console games'  = @('static recompilation video game console', 'high-level emulation game console', 'video game console emulation preservation porting',
                           'static binary translation console games native port', 'decompilation video game reverse engineering port')
    'D fault distance' = @('failure symptom far from root cause fault propagation', 'defect infection failure chain debugging',
                           'error propagation distance fault localization', 'cascading root cause analysis symptom distant software')
    'E agents'         = @('reward hacking coding agents tests', 'specification gaming large language model agents passing tests',
                           'context compression long-horizon agents drift', 'summarization drift LLM agent memory',
                           'LLM agents reverse engineering binary analysis human collaboration', 'overfitting to tests automated program repair')
    'F one fabric'     = @('hardware software co-design game console implicit dependencies', 'implicit platform dependencies software porting',
                           'software portability hidden assumptions hardware timing', 'holistic system view program operating system hardware coupling porting')
}
$rows = New-Object System.Collections.Generic.List[string]
foreach ($topic in $queries.Keys) {
    foreach ($q in $queries[$topic]) {
        $url = 'https://api.openalex.org/works?per-page=12&select=id,doi,title,publication_year,cited_by_count,primary_location&search=' +
               [uri]::EscapeDataString($q)
        try {
            $r = Invoke-RestMethod -Uri $url -TimeoutSec 60 -Headers @{ 'User-Agent' = 'prior-work-check (local research)' }
            foreach ($w in $r.results) {
                $venue = ''
                if ($w.primary_location -and $w.primary_location.source) { $venue = $w.primary_location.source.display_name }
                $id = if ($w.doi) { $w.doi } else { $w.id }
                $rows.Add(($topic, $q, $w.publication_year, $w.cited_by_count, ($w.title -replace '\s+', ' '), $venue, $id) -join "`t")
            }
        } catch {
            $rows.Add(($topic, $q, '', '', "SEARCH FAILED: $($_.Exception.Message)", '', '') -join "`t")
        }
        Start-Sleep -Milliseconds 400
    }
}
[IO.File]::WriteAllLines($Out, $rows, (New-Object Text.UTF8Encoding $false))
"$($rows.Count) lines -> $Out"
