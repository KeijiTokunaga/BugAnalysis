import test from 'node:test'
import assert from 'node:assert/strict'
import { mkdtempSync, rmSync } from 'node:fs'
import { tmpdir } from 'node:os'
import { join } from 'node:path'
import { DatabaseSync } from 'node:sqlite'
import { execFileSync } from 'node:child_process'
import { CopilotClient, type CreateSessionOptions } from '@microsoft/copilot-sdk'
import { infer } from './copilot.ts'
import {
  evidence,
  generate,
  observation,
  audioAnswerContext,
  choices,
  result,
  validate,
  review,
  mock,
  prompt,
  unknown,
} from './analysis.ts'

test('40票の入力制限と検出工程', () => {
  for (let i = 1; i <= 40; i++) {
    const id = String(i).padStart(2, '0'),
      e = evidence(id)
    validate(mock(e), e)
    assert.equal(Object.values(e.lines).includes('## 追加資料（26〜40）'), i >= 26)
    assert.ok(Object.keys(e.lines).every(k => !k.startsWith('evaluation/')))
    assert.equal(
      new Set(Object.keys(e.lines).map((k) => k.split(':')[0])).size,
      7,
    )
    assert.doesNotMatch(
      prompt(e, ''),
      /answer-key|current_analysis|現在の分析結果|評価用正解|本質的な混入工程/,
    )
    assert.equal(choices(3, e).length, Number(e.phase.at(-1)) - 4)
  }
  for (const id of ['00', '41', '../01', '1', '01\n'])
    assert.throws(() => evidence(id))
})
test('模擬 SDK でツール拒否と利用量記録を確認', async (t) => {
  const client = CopilotClient.prototype
  t.mock.method(client, 'start', async () => {})
  t.mock.method(client, 'stop', async () => {})
  const auth = { isAuthenticated: true, authType: 'user' }
  t.mock.method(client, 'getAuthStatus', async () => auth)
  const chat = {
    remainingPercentage: 50,
    overageAllowedWithExhaustedQuota: false,
    usageAllowedWithExhaustedQuota: false,
  }
  const premium = { ...chat }
  t.mock.getter(client, 'rpc', () => ({
    account: { getQuota: async () => ({ quotaSnapshots: { chat, premium_interactions: premium } }) },
  }))
  const usage = { inputTokens: 12, outputTokens: 3 }
  let emit: (event: { data: typeof usage }) => void
  t.mock.method(client, 'createSession', async (options: CreateSessionOptions) => {
    assert.deepEqual(options.tools?.availableTools, [])
    assert.deepEqual(options.tools?.excludedTools, ['builtin:*', 'mcp:*', 'custom:*'])
    const deny = options.permissions?.onRequest
    assert.ok(deny)
    for (const kind of ['shell', 'write', 'mcp'])
      assert.deepEqual(await Reflect.apply(deny, undefined, [{ kind }, {}]),
        { kind: 'denied-interactively-by-user' })
    return {
      on(name: string, handler: typeof emit) {
        assert.equal(name, 'assistant.usage')
        emit = handler
      },
      async sendAndWait() {
        emit({ data: usage })
        return { data: { content: 'mock' } }
      },
      async disconnect() {},
    }
  })
  const records: unknown[] = []
  assert.equal(await infer('mock', 'mock', data => records.push(data)), 'mock')
  assert.deepEqual([...records], [{ attempt: 1 }, usage])
  const check = () => infer('mock', 'mock', data => records.push(data))
  auth.authType = 'gh-cli'
  assert.equal(await check(), 'mock')
  auth.isAuthenticated = false
  await assert.rejects(check, /既存認証/)
  auth.isAuthenticated = true
  for (auth.authType of ['env', 'api-key', 'token', 'unknown'])
    await assert.rejects(check, /既存認証/)
  auth.authType = 'gh-cli'
  chat.overageAllowedWithExhaustedQuota = true
  await assert.rejects(check, /超過利用/)
  chat.overageAllowedWithExhaustedQuota = false
  premium.remainingPercentage = 0
  await assert.rejects(check, /超過利用/)
  premium.remainingPercentage = 50
  chat.remainingPercentage = 0
  await assert.rejects(check, /超過利用/)
  assert.equal(records.length, 4)
})

test('壊れたJSON・余計な分類・架空引用を拒否', () => {
  const e = evidence('01'),
    r = JSON.parse(mock(e))
  assert.equal(result(e, r, ['未決定', '支持', choices(2,e)[0], '結合', '採用'], ['未決定']).cause, unknown)
  assert.throws(() => validate('{', e))
  assert.throws(() => validate(JSON.stringify({ ...r, phase: 'SWE.1' }), e))
  for (const insufficient of [true, false])
    assert.throws(() => validate(JSON.stringify({ ...r, cause: {
      ...r.cause, insufficient, body: insufficient ? '十分' : '未確定',
    } }), e), /フラグ/)
  r.cause.refs = ['docs/requirements.md:999']
  assert.throws(() => validate(JSON.stringify(r), e))
})
test('再分析は回答を反転せず、仮説引用と断定を区別する', async () => {
  const e = evidence('02')
  const proposition = observation(e, [], '').options[0]
  const observations = [{ proposition, answer: '不一致' as const }]
  const r = JSON.parse(mock(e))
  const check = (body: string) => validate(JSON.stringify({
    ...r, observations, cause: { ...r.cause, body: body + '。未確定', insufficient: true },
  }), e, observations)
  for (const body of [proposition, '追加回答は「' + proposition + '」という未検証の証言',
    '「' + proposition + '」と異なるわけではない', '「' + proposition + '」との仮説が確認された'])
    assert.throws(() => check(body))
  check('「' + proposition + '」という仮説は未検証。不一致のため再調査')
  const reverse = check('回答からGPS位置は停止したと分かった')
  for (const verdict of ['', 'OKではない', '逆の具体的事実を推測'])
    await assert.rejects(review(reverse, observations, async message => {
      assert.ok(message.includes(JSON.stringify({ observations, report: reverse })))
      return verdict
    }), /整合性/)
  await review(check('不一致のため再調査'), observations, async () => 'OK')
  for (const answer of ['一致','不一致','不明'] as const) {
    const expected = [{ proposition, answer }]
    assert.ok(prompt(e, '', expected).includes(JSON.stringify(expected)))
    const raw = mock(e, false, [answer], expected)
    validate(raw, e, expected)
    assert.throws(() => validate(raw, e, [{ proposition: '別命題', answer }]))
    assert.throws(() => validate(raw, e, [{ proposition, answer: answer === '一致' ? '不一致' : '一致' }]))
    assert.throws(() => validate(mock(e), e, expected))
    for (const field of Object.keys(r)) {
      const bad = JSON.parse(raw)
      bad[field].body = proposition + '。未確定'
      bad[field].insufficient = true
      assert.throws(() => validate(JSON.stringify(bad), e, expected), /転記/)
    }
  }
})
test('票01の追加回答プロンプトは回答済み項目と未回答項目を明確に区別する', (t) => {
  const e = evidence('01')
  const q1 = audioAnswerContext(['未決定'])
  const p1 = prompt(e, q1)
  assert.ok(p1.includes('回答済み={"開発時の想定":"未決定"}'))
  assert.ok(p1.includes('未回答=["決定経緯","実機ログ"]'))
  assert.ok(p1.includes('未回答の項目は未聴取'))
  assert.doesNotMatch(p1, /想定、決定経緯、実機ログの順/)

  const q12 = audioAnswerContext(['未決定', '話し合ったが結論が出なかった'])
  const p12 = prompt(e, q12)
  assert.ok(
    p12.includes(
      '回答済み={"開発時の想定":"未決定","決定経緯":"話し合ったが結論が出なかった"}',
    ),
  )
  assert.ok(p12.includes('未回答=["実機ログ"]'))

  const q123 = audioAnswerContext(['停止', '決定の記録なし', '仮説を裏付ける記録'])
  const p123 = prompt(e, q123)
  assert.ok(
    p123.includes(
      '回答済み={"開発時の想定":"停止","決定経緯":"決定の記録なし","実機ログ":"仮説を裏付ける記録"}',
    ),
  )
  assert.ok(p123.includes('未回答=なし'))

  const cwd = mkdtempSync(join(tmpdir(), 'ivi-01-scope-'))
  t.after(() => rmSync(cwd, { recursive: true, force: true }))
  const run = (input: string) =>
    execFileSync(process.execPath, [join(import.meta.dirname, 'cli.ts'), '01'], {
      cwd,
      input: input.split('').join('\n') + '\n',
      encoding: 'utf8',
    })
  const db = new DatabaseSync(join(cwd, 'ivi.sqlite'))
  t.after(() => db.close())
  const latest = (kind: string) =>
    JSON.parse(
      String(
        db
          .prepare('SELECT data FROM events WHERE kind=? ORDER BY seq DESC LIMIT 1')
          .get(kind)?.data,
      ),
    )

  run('4?')
  const req1 = latest('request')
  const rev1 = latest('revision')
  const prompt1 = prompt(e, req1.dispute)
  assert.ok(prompt1.includes('回答済み={"開発時の想定":"未決定"}'))
  assert.ok(prompt1.includes('未回答=["決定経緯","実機ログ"]'))
  assert.equal(rev1.reason, q1)
  assert.equal(latest('hold').step, '決定経緯')

  run('42?')
  const req2 = latest('request')
  const rev2 = latest('revision')
  const prompt2 = prompt(e, req2.dispute)
  assert.ok(
    prompt2.includes(
      '回答済み={"開発時の想定":"未決定","決定経緯":"話し合ったが結論が出なかった"}',
    ),
  )
  assert.ok(prompt2.includes('未回答=["実機ログ"]'))
  assert.equal(rev2.reason, q12)
  assert.equal(latest('hold').step, 'ログ調査')
})

test('CLI 再現性・再調査・保留復帰・履歴', (t) => {
  const cwd = mkdtempSync(join(tmpdir(), 'ivi-test-'))
  t.after(() => rmSync(cwd, { recursive: true, force: true }))
  const run = (input: string, ...args: string[]) =>
    execFileSync(
      process.execPath,
      [join(import.meta.dirname, 'cli.ts'), '01', ...args],
      { cwd, input: input.split('').join('\n') + '\n', encoding: 'utf8' },
    )
  const first = run('13111211')
  assert.equal(first, run('13111211'))
  assert.equal(first, run('13111211'))
  const db = new DatabaseSync(join(cwd, 'ivi.sqlite'))
  const rows = (kind: string) =>
    db
      .prepare('SELECT data FROM events WHERE kind=? ORDER BY seq')
      .all(kind)
      .map((x) => JSON.parse(String(x.data)))
  assert.equal(rows('result').length, 3)
  assert.equal(rows('qa').length, 21)
  assert.equal(rows('usage')[0].attempt, 0)
  const final = rows('result')[0]
  assert.equal(final.injectionPhase, 'SWE.1')
  assert.equal(final.shouldDetectPhase, 'SWE.5')
  assert.equal(final.detectionPhase, 'SWE.6')
  run('1311121')
  run('1', '--resume')
  assert.deepEqual(rows('result').at(-1), final)
  run('1311121')
  assert.equal(rows('hold').at(-1).step, '本人承認')
  run('0', '--resume')
  assert.equal(rows('result').length, 4)
  assert.equal(rows('approval').at(-1).approved, false)
  run('rrr?')
  assert.equal(rows('hold').at(-1).objections, 2)
  assert.match(run('r?', '--resume'), /再調査は2回まで/)
  run('1?')
  assert.match(run('3111211', '--resume'), /2\. 決定経緯/)
  assert.deepEqual(rows('result').at(-1), final)
  run('1r13111211')
  assert.equal(rows('objection').length, 3)
  assert.equal(rows('result').at(-1).cause, unknown)
  for (const answers of ['0311121', '1310121', '1311021', '1311421', '1301121', '1321121']) {
    run(answers + '1')
    assert.equal(rows('result').at(-1).injectionPhase, unknown)
  }
  run('13111101')
  assert.equal(rows('result').at(-1).shouldDetectPhase, unknown)
  assert.equal(rows('result').at(-1).measures, unknown)
  for (const [input, expected] of [['1','停止'],['2','音量を下げる'],['3','両方そのまま'],['4','未決定'],['6別','その他 別']]) {
    const out = run('9' + input + '?')
    assert.ok(out.includes('開発時点では、通話中のナビ音声をどのように扱う想定でしたか？'))
    assert.ok(out.includes('優先順位は未記載'))
    const change = rows('revision').at(-1)
    assert.ok(change.after.cause.body.includes(expected))
    assert.notDeepEqual(change.before.cause, change.after.cause)
    assert.equal(rows('hold').at(-1).step, '決定経緯')
  }
  run('5')
  assert.deepEqual(rows('hold').at(-1).info, [])
  run('21113211','--resume')
  assert.equal(rows('result').at(-1).injectionPhase,'SWE.3')
  const discussion = run('45')
  assert.match(discussion, /開発中に、通話中のナビ音声をどうするか話し合ったことはありますか？/)
  assert.match(discussion, /話題に出なかった.*結論が出なかった.*後日決める.*過去の機種.*先輩保留.*その他/)
  assert.deepEqual(rows('hold').at(-1).info, ['未決定'])
  assert.match(run('2?', '--resume'), /3\. ログ調査/)
  for (const [input, cause, action] of [
    ['1','洗い出し','一覧'], ['2','設計を始めた','議事録'],
    ['3','追跡漏れ','期限'], ['4','引き継ぐ','過去機種'], ['6別','その他 別','要件'],
  ]) {
    run('4' + input + '111211')
    const change = rows('revision').at(-1)
    assert.ok(change.after.cause.body.includes(cause))
    assert.ok(change.after.prevent.body.includes(action))
    assert.equal(change.after.cause.insufficient, true)
    assert.equal(rows('result').at(-1).injectionPhase, unknown)
    assert.equal(rows('result').at(-1).measures, unknown)
  }
  const firstQuestions = new Set<string>()
  for (let i = 2; i <= 40; i++) {
    const id = String(i).padStart(2, '0')
    const before = rows('result').length
    const repeat = () => execFileSync(process.execPath,
      [join(import.meta.dirname, 'cli.ts'), id],
      { cwd, input: '1\n1\n1\n1\n0\n0\n1\n', encoding: 'utf8' })
    const output = repeat()
    const e = evidence(id)
    const first = observation(e, [], '')
    firstQuestions.add(first.question)
    const next = observation(e, [first.options[0]], '')
    assert.ok(output.includes(first.question) && output.includes(next.question))
    const upstream = observation(e, [first.options[1]], '')
    assert.notEqual(next.question, upstream.question)
    assert.match(observation(e, [unknown], '').reason, /不足/)
    if (id === '09') assert.match(first.question, /設定ファイル/)
    if (id === '20') assert.match(first.question, /OTA更新の不整合/)
    if (id === '04') {
      assert.equal(observation(e, [unknown], '再生位置の復元').question, next.question)
      const branch = (input: string, ...args: string[]) => execFileSync(process.execPath,
        [join(import.meta.dirname, 'cli.ts'), id, ...args], {cwd, input, encoding:'utf8'})
      assert.ok(branch('2\n?\n').includes(upstream.question))
      const expected = [{ proposition: first.options[0], answer: '不一致' }]
      assert.deepEqual(rows('qa').at(-1).response, expected[0])
      for (const kind of ['request', 'revision', 'hold'])
        assert.deepEqual(rows(kind).at(-1).observations, expected)
      assert.ok(branch('?\n', '--resume').includes(upstream.question))
      branch('1\nr\n?\n', '--resume')
      assert.deepEqual(rows('hold').at(-1).observations, [...expected, { proposition: upstream.options[0], answer: '一致' }])
      db.exec("UPDATE events SET prompt='ivi-5' WHERE seq=(SELECT max(seq) FROM events)")
      assert.throws(() => branch('?\n', '--resume'), /同じ資料・版/)
      assert.match(branch('0\n?\n'), /最初の記録が不足/)
      assert.equal(rows('hold').at(-1).observations[0].answer, '不明')
    }
    assert.doesNotMatch(output, /通話中のナビ音声|issue-01\./)
    assert.equal(repeat(), output)
    assert.equal(repeat(), output)
    assert.equal(rows('result').length, before + 3)
    const approved = rows('result').at(-1)
    assert.equal(approved.cause, unknown)
    assert.equal(approved.injectionPhase, unknown)
    assert.equal(approved.measures, unknown)
    const approval = (input: string, ...args: string[]) => execFileSync(process.execPath,
      [join(import.meta.dirname, 'cli.ts'), id, ...args], { cwd, input, encoding: 'utf8' })
    approval('1\n1\n1\n1\n0\n0\n?\n')
    assert.equal(rows('hold').at(-1).step, '本人承認')
    assert.equal(rows('result').length, before + 3)
    approval('1\n', '--resume')
    assert.deepEqual(rows('result').at(-1), approved)
  }
  assert.equal(firstQuestions.size, 39)
  db.close()
})

test('形式NGと監査NGは再生成1回まで。通信失敗は再送しない', async () => {
  const e = evidence('01')
  const valid = mock(e)
  const rejected: number[] = []
  const run = (raw: string[], verdict: string[]) => generate(
    async () => raw.shift()!, data => validate(data, e),
    r => review(r, [], async () => verdict.shift()!),
    n => rejected.push(n))
  await run(['{', valid], ['OK'])
  await run([valid, valid], ['NG', 'OK'])
  await assert.rejects(run([valid, valid], ['NG', 'NG']))
  assert.deepEqual(rejected, [1, 1, 1, 2])
  let calls = 0
  await assert.rejects(generate(async () => valid, raw => validate(raw, e),
    async () => { calls++; throw Error('通信失敗') }, () => assert.fail()), /通信失敗/)
  assert.equal(calls, 1)
})

test('引用種別、証言不足、追加試験行の工程を検証', () => {
  const e = evidence('01')
  const r = validate(mock(e), e)
  for (const key of ['fact','cause','gap'] as const) {
    const bad = structuredClone(r)
    bad[key].refs = ['issues/issue-01.md:9']
    assert.throws(() => validate(JSON.stringify(bad), e))
  }
  const a = [ '停止', ...[1,2,3,4].map(i => choices(i, e)[0]) ]
  for (const trace of [unknown, '想定と異なる記録']) {
    const info = ['停止', '承認済み要件', trace]
    assert.equal(result(e, r, a, info).cause, unknown)
    assert.throws(() => validate(JSON.stringify(r), e, [], info), /裏付け不足/)
  }
  const added = evidence('27')
  const report = validate(mock(added), added)
  report.gap = { body: '逆順応答なし', refs: ['docs/test-spec.md:23'], insufficient: false }
  a[3] = '単体の条件不足'
  assert.equal(result(added, report, a, []).shouldDetectPhase, unknown)
  assert.equal(result({ ...added, phase: 'SWE.5' }, report, a, []).shouldDetectPhase, 'SWE.4')
})
