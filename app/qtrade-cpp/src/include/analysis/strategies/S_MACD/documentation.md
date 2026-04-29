# MACD

>version = "1.0.0" <br>
>name = "S_MACD" <br>
>developer = "QTrade" <br>
>lastUpdateTime = "" <br>
---


## About


## Settings
Settings can produce different results by changing the working logic or control mechanisms of the strategy.
**Please do not test with real money.**

### Entry Protection
These settings specify which rules the strategy should pay attention to when entering trades.
| type                         | variable                     | json(c)            | options                        | about                                                                                                                                                                                | defaults                       |
| ---------------------------- | ---------------------------- | ------------------ | ------------------------------ | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------ | ------------------------------ |
| enum                         | sMACD::entryProtection::CheckCandle |                    | `EntryCandle`-`CurrentCandle` | Defines what definitions the "CheckCandle" variable type can have.                                                                                                                   | `EntryCandle`, `CurrentCandle` |
| bool                         | useProtectionRules           | useProtectionRules | `true`/`false`                | Defines whether these settings will be used or not.                                                                                                                                  | `true`                         |
| entryProtection::CheckCandle | checkCandle                  | checkCandle        | `EntryCandle`/`CurrentCandle` | Define which candle on the chart (related to the "Entry") will be controlled.                                                                                                        | `CurrentCandle`                |
| bool                         | trendProtection              | trendProtection    | `true`/`false`                | Defines forcing "Entrys" to be taken only in the direction of the trend.                                                                                                             | `true`                         |
| bool                         | sideProtection               | sideProtection     | `true`/`false`                | Defines forcing the "Entry" only when the necessary momentum for reversal is present. (Only LONG if the “lines” is below "Zero Line"/Only SHORT if the “lines” is above "Zero Line") | `true`                         |
| double                       | zeroLineTolerance            | zeroLineTolerance  | `Decimal Number`               | Defines how far the “Lines” should be from the “Zero Line” for “Entry”.                                                                                                              | `0.0`                          |
