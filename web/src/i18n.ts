import type { SourceError, SourceKind } from './sources'

export type Lang = 'uk' | 'en'

interface SourceText { name: string; hint: string }

const uk = {
  title: 'VibroScope - діагностика механізмів за вібрацією',
  tagline: 'Діагностика механізмів за звуком і вібрацією',
  switchLang: 'English',
  pick: 'Звідки брати сигнал',
  wear: 'Знос шестерні', file: 'Запис', start: 'Почати', stop: 'Зупинити', relearn: "Запам'ятати новий стан",
  unsupported: 'немає на цьому пристрої',
  sources: {
    simulator: { name: 'Симулятор', hint: "Віртуальний редуктор. Дайте програмі 8 секунд запам'ятати справний стан, а потім збільште знос." },
    microphone: { name: 'Мікрофон', hint: 'Покладіть пристрій поруч із вентилятором, насосом чи двигуном. Положення мікрофона потім не змінюйте.' },
    motion: { name: 'Датчик руху телефона', hint: 'Покладіть телефон на корпус механізму. Датчик бачить вібрації до 30 Гц.' },
    serial: { name: 'USB-датчик', hint: 'Arduino або ESP32 з акселерометром. Прошивка лежить у репозиторії. Потрібен Chrome або Edge на комп\'ютері.' },
    recording: { name: 'Аудіозапис', hint: 'Файл WAV, MP3 або M4A. Його початок вважається справним станом.' },
  } as Record<SourceKind, SourceText>,
  idle: 'Очікує на сигнал', idleDetail: 'Оберіть джерело й натисніть «Почати».',
  waiting: 'Слухаю…', waitingDetail: 'Перші дані з\'являться за кілька секунд.',
  learning: "Запам'ятовую справний стан", learningDetail: 'Механізм має працювати як зазвичай.',
  normal: 'Без змін', normalDetail: 'Сигнал такий самий, як у справному стані.',
  changed: 'Стан змінився', changedDetail: 'Сигнал стійко відрізняється від справного стану. Варто оглянути механізм.',
  ended: 'Джерело зупинилося. Останній результат лишився на екрані.',
  tooShort: 'Сигнал закінчився раніше, ніж вдалося запам\'ятати справний стан.',
  u: 'Інтегральна оцінка U', uNote: 'Скільки в сигналі складових, вищих за шум',
  nu: 'Відношення ν = H/U', nuNote: 'Росте, коли енергія переходить на високі частоти',
  deviation: 'Відхилення від норми', deviationNote: 'У стандартних відхиленнях, межа - 4',
  peak: 'Найгучніша частота', peakNote: 'Головна складова спектра', hz: 'Гц', khz: 'кГц',
  trend: 'Відхилення в часі', trendHint: 'Смуга - норма, червоні точки - зміна стану. Наведіть, щоб побачити значення.',
  spectrum: 'Спектр', spectrumHint: 'Рівень у дБ відносно порогу шуму (пунктир), частота в герцах. Наведіть, щоб побачити значення.',
  db: 'дБ', point: (deviation: string, status: string) => `${deviation} σ, ${status}`,
  howTitle: 'Як це працює',
  how: 'Справний механізм звучить щоразу однаково. Програма розкладає сигнал у спектр Фур\'є, зводить його до двох чисел U та ν і запам\'ятовує їхній звичайний розкид. Якщо числа стійко виходять за нього, стан механізму змінився. Розрахунки написано на C++ і скомпільовано у WebAssembly.',
  limits: 'Метод помічає зміну, але не називає несправну деталь. Гучність, швидкість обертання чи сторонній шум теж змінюють сигнал.',
  privacy: 'Звук і дані датчиків обробляються на вашому пристрої й нікуди не надсилаються.',
  errors: {
    unsupported: 'Браузер не підтримує це джерело. Спробуйте симулятор або інший пристрій.',
    denied: 'Немає доступу до датчика. Дозвольте його в налаштуваннях сайту й спробуйте ще раз.',
    noFile: 'Спершу оберіть файл.',
    noData: 'Джерело не дає даних, які можна прочитати.',
  } as Record<SourceError['reason'], string>,
  failure: (text: string) => `Не вдалося почати: ${text}`,
}

export type Strings = typeof uk

const en: Strings = {
  title: 'VibroScope - machine diagnostics by vibration',
  tagline: 'Machine diagnostics by sound and vibration',
  switchLang: 'Українська',
  pick: 'Where the signal comes from',
  wear: 'Gear wear', file: 'Recording', start: 'Start', stop: 'Stop', relearn: 'Learn the new state',
  unsupported: 'not on this device',
  sources: {
    simulator: { name: 'Simulator', hint: 'A virtual gearbox. Give the program 8 seconds to learn the healthy state, then raise the wear.' },
    microphone: { name: 'Microphone', hint: 'Put the device next to a fan, pump or motor. Do not move the microphone afterwards.' },
    motion: { name: 'Phone motion sensor', hint: 'Put the phone on the body of the machine. The sensor sees vibrations up to 30 Hz.' },
    serial: { name: 'USB sensor', hint: 'An Arduino or ESP32 with an accelerometer. The firmware is in the repository. Needs desktop Chrome or Edge.' },
    recording: { name: 'Audio recording', hint: 'A WAV, MP3 or M4A file. Its beginning is taken as the healthy state.' },
  },
  idle: 'Waiting for a signal', idleDetail: 'Pick a source and press Start.',
  waiting: 'Listening…', waitingDetail: 'The first data appears in a few seconds.',
  learning: 'Learning the healthy state', learningDetail: 'The machine should run as usual.',
  normal: 'No change', normalDetail: 'The signal is the same as in the healthy state.',
  changed: 'The state has changed', changedDetail: 'The signal steadily differs from the healthy state. The machine is worth a look.',
  ended: 'The source has stopped. The last result stays on screen.',
  tooShort: 'The signal ended before the healthy state was learned.',
  u: 'Integral estimate U', uNote: 'How much of the signal rises above the noise',
  nu: 'Ratio ν = H/U', nuNote: 'Grows when energy moves to high frequencies',
  deviation: 'Distance from normal', deviationNote: 'In standard deviations, the limit is 4',
  peak: 'Loudest frequency', peakNote: 'The main component of the spectrum', hz: 'Hz', khz: 'kHz',
  trend: 'Distance from normal over time', trendHint: 'The band is normal, red dots are a changed state. Hover to see values.',
  spectrum: 'Spectrum', spectrumHint: 'Level in dB from the noise threshold (dashed), frequency in hertz. Hover to see values.',
  db: 'dB', point: (deviation, status) => `${deviation} σ, ${status}`,
  howTitle: 'How it works',
  how: 'A healthy machine sounds the same every time. The program turns the signal into a Fourier spectrum, reduces it to two numbers, U and ν, and learns how much they normally vary. When they steadily leave that range, the state of the machine has changed. The maths is written in C++ and compiled to WebAssembly.',
  limits: 'The method notices a change but does not name the faulty part. Loudness, speed or outside noise change the signal too.',
  privacy: 'Sound and sensor data are processed on your device and are not sent anywhere.',
  errors: {
    unsupported: 'The browser does not support this source. Try the simulator or another device.',
    denied: 'No access to the sensor. Allow it in the site settings and try again.',
    noFile: 'Choose a file first.',
    noData: 'The source gives no readable data.',
  },
  failure: (text) => `Could not start: ${text}`,
}

export const STRINGS: Record<Lang, Strings> = { uk, en }

export function detectLang(search: string, saved: string | null, browser: string): Lang {
  for (const lang of [new URLSearchParams(search).get('lang'), saved]) {
    if (lang === 'uk' || lang === 'en') return lang
  }
  return browser.startsWith('uk') ? 'uk' : 'en'
}
