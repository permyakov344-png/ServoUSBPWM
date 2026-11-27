# HTTP API

Плата поднимает веб-сервер на порту 80 в собственной Wi-Fi сети. Адрес: `http://192.168.4.1`.

## GET /

Отдаёт HTML-страницу управления.

## GET /status

Текущее состояние в JSON.

```json
{
  "min": 600,
  "max": 2000,
  "center": 1520,
  "current": 1520,
  "volt": 5.02
}
```

| Поле | Тип | Описание |
|---|---|---|
| `min` | int | минимальный импульс, мкс |
| `max` | int | максимальный импульс, мкс |
| `center` | int | центральный импульс, мкс |
| `current` | int | текущий импульс, мкс |
| `volt` | float | напряжение питания сервы, В; `0` если делитель не подключён |

## GET /set?a=<мкс>

Выставляет импульс на серве.

- `a` — целое, микросекунды
- значение зажимается в диапазон `min…max`
- ответ: `OK`

```
GET /set?a=1520
```

## GET /cfg?min=<мкс>&center=<мкс>&max=<мкс>

Меняет границы калибровки.

Условия приёма:

- все три параметра переданы
- `min < center < max`
- `min >= 400`
- `max <= 2600`

Ответы:

- `CONFIG_SAVED` — применено
- `INVALID` — нарушены условия
- `MISSING` — не хватает параметра

```
GET /cfg?min=700&center=1500&max=2300
```

Изменения действуют до выключения питания.

## Коды ошибок

| Код | Когда |
|---|---|
| 400 | в `/set` нет аргумента `a`, в `/cfg` нет одного из трёх |

## Примеры

PowerShell:

```powershell
curl http://192.168.4.1/status
curl "http://192.168.4.1/set?a=1500"
```

Python:

```python
import json, urllib.request

base = "http://192.168.4.1"
print(json.load(urllib.request.urlopen(f"{base}/status")))

urllib.request.urlopen(f"{base}/set?a=1400")
for us in range(600, 2001, 50):
    urllib.request.urlopen(f"{base}/set?a={us}")
```
