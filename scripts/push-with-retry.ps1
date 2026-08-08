[CmdletBinding()]
param(
    [string]$Repository = (Split-Path -Parent $PSScriptRoot),
    [string]$Remote = "origin",
    [ValidateRange(1, 4)]
    [int]$MaxAttempts = 4
)

$ErrorActionPreference = "Stop"
$RetryDelaysSeconds = @(10, 30, 60)
$Repository = (Resolve-Path -LiteralPath $Repository).Path

function Test-GitHubConnectivity {
    param([string]$Branch)

    $tcpReachable = Test-NetConnection github.com -Port 443 -InformationLevel Quiet -WarningAction SilentlyContinue
    if (-not $tcpReachable) {
        Write-Warning "GitHub HTTPS port 443 is unreachable."
        return $false
    }

    $previousErrorActionPreference = $ErrorActionPreference
    $ErrorActionPreference = "Continue"
    try {
        $remoteResult = & git -C $Repository -c "safe.directory=$Repository" ls-remote --heads $Remote "refs/heads/$Branch" 2>&1
        $remoteExitCode = $LASTEXITCODE
    }
    finally {
        $ErrorActionPreference = $previousErrorActionPreference
    }

    if ($remoteExitCode -ne 0) {
        Write-Warning "git ls-remote failed: $($remoteResult -join ' ')"
        return $false
    }

    return $true
}

if (-not (Test-Path -LiteralPath (Join-Path $Repository ".git"))) {
    throw "Not a Git worktree: $Repository"
}

$branch = (& git -C $Repository -c "safe.directory=$Repository" rev-parse --abbrev-ref HEAD).Trim()
if ($LASTEXITCODE -ne 0 -or $branch -eq "HEAD") {
    throw "The current checkout is detached; refusing to push."
}

$localSha = (& git -C $Repository -c "safe.directory=$Repository" rev-parse HEAD).Trim()
if ($LASTEXITCODE -ne 0) {
    throw "Unable to read local HEAD."
}

$pushUrl = (& git -C $Repository -c "safe.directory=$Repository" remote get-url --push $Remote).Trim()
if ($LASTEXITCODE -ne 0) {
    throw "Unable to read push URL for remote '$Remote'."
}

Write-Host "Branch: $branch"
Write-Host "Remote: $pushUrl"
Write-Host "Local HEAD: $localSha"

for ($attempt = 1; $attempt -le $MaxAttempts; $attempt++) {
    if ($attempt -gt 1) {
        $delay = $RetryDelaysSeconds[$attempt - 2]
        Write-Warning "Push attempt $($attempt - 1) failed. Retrying in $delay seconds..."
        Start-Sleep -Seconds $delay
    }

    Write-Host "Attempt $attempt of ${MaxAttempts}: checking GitHub connectivity..."
    if (-not (Test-GitHubConnectivity -Branch $branch)) {
        continue
    }

    Write-Host "Pushing $branch without force..."
    $previousErrorActionPreference = $ErrorActionPreference
    $ErrorActionPreference = "Continue"
    try {
        $pushResult = & git -C $Repository -c "safe.directory=$Repository" push $Remote "HEAD:refs/heads/$branch" 2>&1
        $pushExitCode = $LASTEXITCODE
    }
    finally {
        $ErrorActionPreference = $previousErrorActionPreference
    }

    if ($pushExitCode -ne 0) {
        Write-Warning "git push failed: $($pushResult -join ' ')"
        continue
    }

    $previousErrorActionPreference = $ErrorActionPreference
    $ErrorActionPreference = "Continue"
    try {
        $remoteLine = & git -C $Repository -c "safe.directory=$Repository" ls-remote --heads $Remote "refs/heads/$branch" 2>&1
        $remoteExitCode = $LASTEXITCODE
    }
    finally {
        $ErrorActionPreference = $previousErrorActionPreference
    }

    if ($remoteExitCode -ne 0) {
        Write-Warning "Push completed, but remote SHA verification failed: $($remoteLine -join ' ')"
        continue
    }

    $remoteSha = (($remoteLine | Select-Object -First 1) -split "\s+")[0]
    if ($remoteSha -ne $localSha) {
        Write-Warning "Push completed, but remote SHA '$remoteSha' does not match local HEAD '$localSha'."
        continue
    }

    Write-Host "Push verified: remote $branch matches local HEAD $localSha"
    exit 0
}

Write-Error "Push failed after $MaxAttempts. Local commits and the worktree were not changed."
exit 1
