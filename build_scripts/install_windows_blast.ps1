# Test dependency for GitHub Actions only. BLAST+ is not part of the ZIP.
$ErrorActionPreference = 'Stop'
$version = '2.16.0'
$archive = "ncbi-blast-$version+-x64-win64.tar.gz"
$url = "https://ftp.ncbi.nlm.nih.gov/blast/executables/blast+/$version/$archive"
Invoke-WebRequest $url -OutFile "$env:RUNNER_TEMP/$archive"
tar -xzf "$env:RUNNER_TEMP/$archive" -C $env:RUNNER_TEMP
if ($LASTEXITCODE) { throw 'Could not extract BLAST+' }
"$env:RUNNER_TEMP\ncbi-blast-$version+\bin" >> $env:GITHUB_PATH
