# Known order data isolates sales calculations from checkout.
$s = Invoke-Pizza 'E01' @('') -Executable 'test_sales.exe'
Check-Result 'E01' ($s.Contains('No completed orders yet.')) 'Missing orders file shows the empty state'
$known = @('1|1001|Thin and Crispy|12|Supreme|2|28.00',
           '2|1002|Hand Tossed|14|BBQ Chicken|1|18.50')
$known | Set-Content -LiteralPath orders.txt -Encoding ascii
$s = Invoke-Pizza 'E02' @('') -Executable 'test_sales.exe'
Check-Result 'E02' ($s.Contains('Completed orders: 2') -and $s.Contains('Pizzas sold: 3') -and
    $s.Contains('Sales revenue: $46.50') -and $s -match '12 inch\s+2\s+\$\s*28\.00' -and
    $s -match '14 inch\s+1\s+\$\s*18\.50') 'Fixture totals and both size breakdowns match'
Add-Content -LiteralPath orders.txt -Value 'malformed'
$s = Invoke-Pizza 'E03' @('') -Executable 'test_sales.exe'
Check-Result 'E03' ($s.Contains('Check order row 3') -and -not $s.Contains('Sales revenue:')) 'Corrupt row is reported and partial totals are withheld'
@($known[0],$known[0]) | Set-Content -LiteralPath orders.txt -Encoding ascii
$s = Invoke-Pizza 'E04' @('') -Executable 'test_sales.exe'
Check-Result 'E04' ($s.Contains('Check order row 2') -and -not $s.Contains('Sales revenue:')) 'Duplicate order ID is rejected'
