# Starts the app with clean data and exercises the real front desk menus.
$s = Invoke-Pizza 'A01' @('abc','3','manager','wrong','3','manager','Pizza103','0','0')
Check-Result 'A01' ($s.Contains('Enter a whole number') -and
    $s.Contains('Manager login failed') -and $s.Contains('========== MANAGER ==========')) 'Bad input and password rejected; valid manager signs in'
$s = Invoke-Pizza 'A02' @('2','Alice Test','13800138000','50',
    '1','1001','13900139000','1','1001','13800138000','3','5.25','2','0','0')
Check-Result 'A02' ($s.Contains('Your account number is 1001') -and
    $s.Contains('does not match') -and $s.Contains('Signed in as Alice Test') -and
    $s.Contains('Available balance: $55.25') -and -not $s.Contains('========== MANAGER ==========')) 'Registration, phone validation, customer access and top-up'
$s = Invoke-Pizza 'A03' @('3','manager','Pizza103','2','1','Bob Test','13900139000','0',
    '2','2','1002','Bob Updated','13900139001','2','4','2','3','1002','1','0','0')
Check-Result 'A03' ($s.Contains('New account number: 1002') -and $s.Contains('Account updated.') -and
    $s.Contains('Bob Updated') -and $s.Contains('Account removed.') -and
    -not ((Get-Content customers.dat -Raw).Contains('1002|'))) 'Manager adds, edits, lists and removes a customer'
$s = Invoke-Pizza 'A04' @('1','1001','13800138000','2','0','0')
Check-Result 'A04' ($s.Contains('Available balance: $55.25')) 'Balance persists on restart'
Set-Content -LiteralPath pizza_prices.txt -Value 'bad menu' -Encoding ascii
$s = Invoke-Pizza 'A05' @('0') -ExitCode 1
Check-Result 'A05' ($s.Contains('Cannot read pizza_prices.txt') -and
    (Get-Content pizza_prices.txt) -eq 'bad menu') 'Corrupt startup data is reported and preserved'
