import requests
import csv
import sys

# Script exchange timeframe candleDataLength
n = len(sys.argv)
if (n != 4):
    print("Python Error")
    exit(1)

exchange = sys.argv[1]
timeframe = sys.argv[2]
candleDataLength = sys.argv[3]

url = f"https://api.binance.com/api/v3/klines?symbol={exchange}&interval={timeframe}&limit={candleDataLength}"
response = requests.get(url)
data = response.json()

with open("data.csv", "w", newline='') as file:
    writer = csv.writer(file)
    # Header(optional)
    writer.writerow(["open_time", "open", "high", "low", "close", "volume", "close_time"])
    
    for candle in data:
        writer.writerow([
            candle[0],  # open time
            candle[1],  # open
            candle[2],  # high
            candle[3],  # low
            candle[4],  # close
            candle[5],  # volume
            candle[6],  # close time
        ])

print("Python Exit")
exit(0)
