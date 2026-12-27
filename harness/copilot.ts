import { CopilotClient } from '@microsoft/copilot-sdk'
import { mkdtempSync, rmSync } from 'node:fs'
import { tmpdir } from 'node:os'
import { join } from 'node:path'

async function withClient<T>(
  run: (client: CopilotClient, directory: string, authenticated: boolean) => Promise<T>,
) {
  const workingDirectory = mkdtempSync(join(tmpdir(), 'ivi-'))
  const { PATH, HOME, USER, TMPDIR } = process.env
  const client = new CopilotClient({
    mode: 'empty',
    runtime: {
      kind: 'spawned-stdio',
      baseDirectory: workingDirectory,
      workingDirectory,
      env: { PATH, HOME, USER, TMPDIR },
    },
    github: { useLoggedInUser: true },
  })
  try {
    await client.start()
    const auth = await client.getAuthStatus()
    if (import.meta.main)
      console.log('Authenticated:', auth.isAuthenticated, 'type:',
        ['user', 'account', 'gh-cli'].find(type => type === auth.authType) ?? 'other')
    const allowed = auth.isAuthenticated && (auth.authType === 'user' || auth.authType === 'gh-cli')
    return await run(client, workingDirectory, allowed)
  } finally {
    try {
      await client.stop()
    } finally {
      rmSync(workingDirectory, { recursive: true, force: true })
    }
  }
}

if (import.meta.main) {
  try {
    const ok = await withClient(async (_, __, authenticated) => authenticated)
    console.log('Copilot authentication allowed:', ok)
    if (!ok) process.exitCode = 1
  } catch {
    console.error('SDK startup, authentication check or shutdown failed')
    process.exitCode = 1
  }
}

export async function infer(
  prompt: string,
  model: string,
  record: (data: unknown) => void,
) {
  return withClient(async (client, workingDirectory, authenticated) => {
    if (!authenticated)
      throw Error('Copilot CLI または GitHub CLI の既存認証が必要')
    const { quotaSnapshots } = await client.rpc.account.getQuota({})
    const chat = quotaSnapshots.chat
    if (!chat || !(chat.remainingPercentage > 0) ||
        !((quotaSnapshots.premium_interactions?.remainingPercentage ?? 0) > 0) ||
        Object.values(quotaSnapshots).some(q =>
          q?.overageAllowedWithExhaustedQuota !== false ||
          q.usageAllowedWithExhaustedQuota !== false))
      throw Error('契約内の残量または超過利用の禁止を確認できません')
    const session = await client.createSession({
      model,
      workingDirectory,
      enableConfigDiscovery: false,
      tools: {
        availableTools: [],
        excludedTools: ['builtin:*', 'mcp:*', 'custom:*'],
      },
      state: { infiniteSessions: { enabled: false } },
      permissions: { onRequest: () => ({ kind: 'denied-interactively-by-user' }) },
    })
    session.on('assistant.usage', (event) => record(event.data))
    try {
      record({ attempt: 1 })
      return (await session.sendAndWait({ prompt }, 90000))?.data.content ?? ''
    } finally {
      await session.disconnect()
    }
  })
}
