# Exercises checkout through the same entry point a customer uses.
$alice = @('1','1001','13800138000')
$bob = @('1','1002','13900139000')
$two = @('4','1','2','1','2')
$one = @('4','1','2','1','1')
$s = Invoke-Pizza 'D01' (@('2','Alice Test','13800138000','50','2','Bob Test','13900139000','0') +
    $alice + @('4','1','2','1','31') + $two + @('n','2','5','0','0'))
Check-Result 'D01' ($s.Contains('Enter a whole number') -and $s.Contains('Order cancelled.') -and
    $s.Contains('Available balance: $50.00') -and -not (Test-Path orders.txt)) 'Invalid quantity and cancellation leave funds and orders unchanged'
$s = Invoke-Pizza 'D02' ($alice + $two + @('y','5','0') + $bob + $one + @('2','5','0','0'))
$rows = @(Get-Content orders.txt)
Check-Result 'D02' ($s.Contains('Order #1 confirmed. Remaining balance: $22.00') -and
    $s.Contains('#1  Thin and Crispy') -and $s.Contains('Insufficient balance') -and
    $s.Contains('You have no completed orders.') -and $rows.Count -eq 1 -and
    $rows[0] -eq '1|1001|Thin and Crispy|12|Supreme|2|28.00') 'One paid order, isolated history and insufficient funds'
$s = Invoke-Pizza 'D03' (@('3','manager','Pizza103','1','2','2','2','11.50','0') +
    $alice + $one + @('y','5','0','0'))
Check-Result 'D03' ($s.Contains('Order #2 confirmed. Remaining balance: $6.50') -and
    (Get-Content orders.txt)[0].EndsWith('|28.00') -and (Get-Content orders.txt)[1].EndsWith('|15.50')) 'Price edit affects the new order only'
Invoke-Pizza 'D04_topup' ($alice + @('3','20','0','0')) | Out-Null
New-Item -ItemType Directory -Path customers.dat.new | Out-Null
$s = Invoke-Pizza 'D04_failure' ($alice + $one + @('y')) -ExitCode 1
Check-Result 'D04' ($s.Contains('Checkout pending') -and
    (Test-Path checkout.pending)) 'Interrupted save retains the pending checkout'
[IO.Directory]::Delete((Join-Path (Get-Location).Path 'customers.dat.new'))
$s = Invoke-Pizza 'D05_recovery' ($alice + @('2','5','0','0'))
$again = Invoke-Pizza 'D05_restart' ($alice + @('2','0','0'))
Check-Result 'D05' ($s.Contains('Available balance: $11.00') -and
    $again.Contains('Available balance: $11.00') -and (Get-Content orders.txt).Count -eq 3 -and
    -not (Test-Path checkout.pending)) 'Recovery finishes exactly once across restarts'
$s = Invoke-Pizza 'D06_stats' @('3','manager','Pizza103','3','0','0')
Check-Result 'D06' ($s.Contains('Completed orders: 3') -and $s.Contains('Pizzas sold: 4') -and
    $s.Contains('Sales revenue: $59.00')) 'Real orders reconcile with manager sales totals'
