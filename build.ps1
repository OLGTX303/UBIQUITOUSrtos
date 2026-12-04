$ErrorActionPreference = 'Stop'
$Project = 'D:\QNX\work\greenhouse_uwb_sil'
$Qcc = 'D:\QNX\qnx800\host\win64\x86_64\usr\bin\qcc.exe'
$env:QNX_HOST = 'D:\QNX\qnx800\host\win64\x86_64'
$env:QNX_TARGET = 'D:\QNX\qnx800\target\qnx'
$env:PATH = "$env:QNX_HOST\usr\bin;$env:PATH"
New-Item -ItemType Directory -Force -Path "$Project\bin" | Out-Null
$Builds = @(
    @{ Name='ipc_broker'; Sources=@("$Project\src\ipc_broker.c", "$Project\src\geometry.c"); Libs=@('-lm') },
    @{ Name='sensor_node'; Sources=@("$Project\src\sensor_node.c", "$Project\src\geometry.c"); Libs=@('-lm') },
    @{ Name='actuator_ctrl'; Sources=@("$Project\src\actuator_ctrl.c"); Libs=@() },
    @{ Name='telemetry_genai_client'; Sources=@("$Project\src\telemetry_genai_client.c"); Libs=@() }
    @{ Name='priority_stress_demo'; Sources=@("$Project\src\priority_stress_demo.c"); Libs=@() }
    @{ Name='race_condition_demo'; Sources=@("$Project\src\race_condition_demo.c"); Libs=@() }
    @{ Name='ipc_blocking_demo'; Sources=@("$Project\src\ipc_blocking_demo.c"); Libs=@() }
)
foreach ($Build in $Builds) {
    Write-Host "Building $($Build.Name)"
    & $Qcc -Vgcc_ntox86_64 -O2 -Wall -Wextra -I "$Project\src" -o "$Project\bin\$($Build.Name)" @($Build.Sources) @($Build.Libs)
    if ($LASTEXITCODE -ne 0) { throw "Build failed: $($Build.Name)" }
}
Write-Host "All QNX x86_64 binaries built in $Project\bin"



