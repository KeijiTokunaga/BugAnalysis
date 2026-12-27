import { DatabaseSync } from 'node:sqlite'
import { createInterface } from 'node:readline'
import { join } from 'node:path'
import { randomUUID } from 'node:crypto'
import {
  evidence,
  generate,
  observation,
  type Response,
  review,
  choices,
  candidates,
  discussionOptions,
  audioAnswerContext,
  steps,
  unknown,
  result,
  prompt,
  mock,
  validate,
  version,
} from './analysis.ts'

const [id, ...args] = process.argv.slice(2)
const resume = args[0] === '--resume'
if (resume) args.shift()
const [flag, modelArg, ...extra] = args
const live =
  flag === '--copilot' &&
  !!modelArg &&
  modelArg !== 'mock-v1' &&
  /^[\w.-]+$/.test(modelArg)
if (
  extra.length ||
  (!live && flag !== undefined)
)
  throw Error('node cli.ts 01 [--resume] [--copilot MODEL]')
const e = evidence(id ?? '')
const db = new DatabaseSync(join(process.cwd(), 'ivi.sqlite'))
db.exec(`CREATE TABLE IF NOT EXISTS events(
  seq INTEGER PRIMARY KEY, time TEXT DEFAULT CURRENT_TIMESTAMP, run TEXT,
  issue TEXT, evidence TEXT, model TEXT, prompt TEXT, kind TEXT, data TEXT)`)
const previous = resume
  ? db
      .prepare('SELECT * FROM events WHERE issue=? ORDER BY seq DESC LIMIT 1')
      .get(id)
  : null
if (
  resume &&
  (!previous ||
    previous.kind !== 'hold' ||
    (live && modelArg !== previous.model) ||
    previous.evidence !== e.version ||
    previous.prompt !== version)
)
  throw Error('同じ資料・版の直近保留がありません')
const run = previous ? String(previous.run) : randomUUID()
const model = previous ? String(previous.model) : live ? modelArg : 'mock-v1'
function save(kind: string, data: unknown) {
  db.prepare(
    'INSERT INTO events(run,issue,evidence,model,prompt,kind,data) VALUES(?,?,?,?,?,?,?)',
  ).run(run, id, e.version, model, version, kind, JSON.stringify(data))
}
const held = previous ? JSON.parse(String(previous.data)) : null
let info: string[] = held?.info ?? []
const observations: Response[] = held?.observations ?? []
if (id !== '01' && observations.length !== info.length) throw Error('観測履歴不一致')
let objections = held?.objections ?? 0
async function send(message: string) {
  return (await import('./copilot.ts')).infer(message, model, d => save('usage', d))
}
async function investigate(dispute = '') {
  try {
    const report = await generate(async attempt => {
      const message = prompt(e, dispute, observations) +
        (attempt === 2 ? '\n前回は検証不合格。引用・形式と回答の整合を再点検して再生成。' : '')
      save('request', { attempt, dispute, live, info, observations, message })
      if (!live) {
        save('usage', { attempt: 0, inputTokens: 0, outputTokens: 0 })
        return mock(e, objections > 0, info, observations)
      }
      const raw = await send(message)
      save('candidate', { attempt, raw })
      return raw
    }, raw => validate(raw, e, observations, info), async candidate => {
      if (!live || !observations.length) return
      await review(candidate, observations, async message => {
        save('auditRequest', { message })
        const verdict = (await send(message)).trim()
        save('review', { verdict, observations })
        return verdict
      })
    }, (attempt, reason) => {
      save('rejected', { attempt, reason })
      console.error(reason, attempt === 1 ? '再生成します' : '上限に達しました')
    })
    save('report', report)
    return report
  } catch (error) {
    const reason = error instanceof Error ? error.name : 'Error'
    save('failed', { stage: '分析・監査', reason })
    throw Error('分析・監査を停止。履歴と認証・利用枠を確認し、新規実行してください')
  }
}
console.log(
  '票',
  id,
  '検出',
  e.phase,
  model,
  live ? '分析・監査に契約枠を使用。検証NG時は1回再生成' : '通信なし',
)
if (!previous) save('snapshot', e.lines)
let report = held
  ? validate(JSON.stringify(held.report), e, observations, info)
  : await investigate()
let answers: string[] = held?.answers ?? []
const input = createInterface({ input: process.stdin })
const iter = input[Symbol.asyncIterator]()
const fields = [
  ['fact'],
  ['cause', 'counter'],
  ['cause'],
  ['gap'],
  ['prevent', 'detect'],
] as const
const labels = {
  fact: '現象',
  cause: '仮説',
  counter: '反証',
  gap: '試験の抜け',
  prevent: '予防',
  detect: '検出',
}
const questions = [
  '再現時にどのような記録が残りましたか？',
  '反証条件を調べても、この原因が有力ですか？',
  '最初に抜けや食い違いが生じたのはどこですか？',
  '発見前のどの試験で見つけられましたか？',
  '予防と検出の両方の案を採用しますか？',
]
const audio = id === '01'
const follow = [
  '開発時点では、通話中のナビ音声をどのように扱う想定でしたか？',
  'その想定は何を根拠に決まりましたか？',
  '通話開始、ナビ再生、音量の順を追える実機ログには何が残っていますか？',
]
const menus = [
  ['停止', '音量を下げる', '両方そのまま', '未決定', '分からない（先輩保留）', 'その他（自由入力）'],
  ['承認済み要件', '会議での口頭合意', '決定の記録なし', 'その他（自由入力）'],
  ['仮説を裏付ける記録', '想定と異なる記録', 'その他（自由入力）'],
]
const why = [
  '通話を優先するとは書かれていますが、ナビを止めるのか、音量を下げるのかは書かれていません。',
  '決めていなかったのか、決めた内容が設計に伝わらなかったのかを切り分けます。',
  '手元のログは現象と参照先だけで、実際にどの音が流れたか分かりません。',
]
const reasons = ['観測できた範囲を区別します。','別の説明が成り立つか確認します。','最初に直すべき資料やコードを選びます。','実際の発見より早く見つけられる試験を選びます。','再発を防ぐ方法と見つける方法を確認します。']
while (true) {
  const i = answers.length,
    approving = i === steps.length,
    collecting = i === 0,
    j = info.length,
    probe = collecting && !audio ? observation(e, info, report.cause.body) : undefined,
    step = approving ? '本人承認' : probe ? ['観測の確認','前後の処理'][j] : collecting ? ['開発時の想定','決定経緯','ログ調査'][j] : steps[i]
  const discussion = audio && collecting && j === 1 && info[0] === '未決定'
  const final = approving ? result(e, report, answers, info) : undefined
  if (final) console.log('確認案', JSON.stringify(final, null, 2))
  const question = approving ? '根拠と未確定項目を確認し、この内容で記録しますか？' : probe ? probe.question : discussion ? '開発中に、通話中のナビ音声をどうするか話し合ったことはありますか？'
    : collecting ? follow[j] : questions[i]
  console.log('\n' + (i + j + (i ? 0 : 1)) + '. ' + step + ' — ' + question)
  console.log('理由', approving ? '本人の承認後にのみ結果を保存します。' : probe ? probe.reason : discussion
    ? '要件にはナビの扱いが書かれていません。話題に出なかったのか、話した後に決まらなかったのかで、次に調べる記録が変わります。'
    : collecting ? why[j] : reasons[i])
  if (collecting) for (const k of probe?.refs ?? ['issues/issue-01.md:9','docs/requirements.md:4','docs/requirements.md:5','logs/issue-01.log:1','logs/issue-01.log:2'])
    console.log('  [' + k + ']', e.lines[k])
  for (const key of approving ? ['fact','cause','counter','gap','prevent','detect'] as const : probe && !j ? ['fact','cause'] as const : collecting && j ? fields[1] : fields[i]) {
    const claim = report[key]
    console.log(labels[key], claim.body)
    for (const k of claim.refs) console.log('  [' + k + ']', e.lines[k])
  }
  const options = approving ? ['本人が承認'] : probe ? probe.options : discussion
    ? [...Object.keys(discussionOptions), '分からない（先輩保留）', 'その他（自由入力）']
    : collecting ? menus[j] : choices(i, e)
  console.log(
    ...options.map((s, n) => n + 1 + ' ' + s),
    approving ? '0 承認せず終了' : '0 証拠不足（未確定）',
    '/ r 異議・再調査（残り' + (2 - objections) + '回） / ? 分からない・先輩に保留',
  )
  const line = await iter.next()
  let value = line.done ? '?' : line.value.trim()
  if (audio && collecting && (j === 0 || discussion) && value === '5') value = '?'
  let free = false
  if (audio && collecting && value === String(options.length)) {
    console.log('内容を入力（100字以内、? で保留）')
    const next = await iter.next()
    value = next.done ? '?' : next.value.trim()
    if (value !== '?') {
      if (!/^[^\x00-\x1f\x7f-\x9f]{1,100}$/.test(value)) continue
      free = true
    }
  }
  if (value === '?') {
    save('hold', { step, question, answers, report: observations.length ? { ...report, observations } : report, info, observations, objections })
    console.log(
      '先輩に「' + step + '」を確認後 node cli.ts ' + id + ' --resume',
    )
    break
  }
  if (!free && value === 'r') {
    if (!live && model !== 'mock-v1') {
      console.log('通信なしで再開中。? で保留し --resume --copilot', model, 'で再開してください')
      continue
    }
    if (objections >= 2) {
      console.log('再調査は2回までです。? で保留できます')
      continue
    }
    save('objection', { step, answers, count: ++objections })
    if (!observations.length) info = []
    report = await investigate(
      step + 'への異議。別仮説を調査。前回 ' + JSON.stringify(report),
    )
    answers = observations.length === 2 ? [info[0]] : []
    continue
  }
  if (!free && (!/^[0-4]$/.test(value) || Number(value) > options.length)) continue
  if (final) {
    save('approval', { question, approved: value === '1' })
    if (value === '1') {
      save('result', final)
      console.log('確認結果', JSON.stringify(final, null, 2))
    } else console.log('未承認のため結果を保存せず終了')
    break
  }
  const answer = free ? 'その他 ' + value : value === '0' ? unknown : options[Number(value) - 1]
  if (collecting && !live && model !== 'mock-v1') {
    console.log('回答未保存。再分析には --resume --copilot', model, 'が必要です')
    continue
  }
  const response: Response | undefined = probe ? {
    proposition: probe.options[0],
    answer: value === '0' ? '不明' : value === '1' ? '一致' : '不一致',
  } : undefined
  save('qa', { step, question, answer, response })
  if (collecting) {
    info.push(answer)
    if (response) observations.push(response)
    const reason = response ? '検証用合成回答（未検証・承認ではない）' + JSON.stringify(observations)
      : audioAnswerContext(info)
    const before = report
    const context = info[0] === '未決定' && info.length >= 2
      ? '合成票01の未検証の証言。話し合いの経緯から原因候補と予防案を具体化する。議事録・実機記録がなく原因は必ず「未確定」、insufficient=true。'
      : ''
    report = await investigate(context + (response ? '' : reason) + ' 前回 ' + JSON.stringify(before))
    save('revision', { reason, observations, before, after: report, from: candidates(before), to: candidates(report) })
    console.log('原因の引用から調べる工程（確定前）', candidates(report).join('、') || unknown)
    console.log('予防案', report.prevent.body, '\n検出案', report.detect.body)
    console.log('再分析の理由', reason, '\n前の仮説', before.cause.body, '\n新しい仮説', report.cause.body)
    if (info.length < (audio ? follow.length : 2)) continue
    answers.push(info[0])
    continue
  }
  answers.push(answer)
}
input.close()
db.close()
