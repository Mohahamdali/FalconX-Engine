import { randomUUID } from 'node:crypto';
import { withTransaction, type Pool, type PoolClient } from '../db.js';
import { hashRefreshToken, newRefreshToken, REFRESH_TOKEN_SECONDS } from './tokens.js';

interface SessionRow {
  id: string;
  user_id: string;
  family_id: string;
  revoked: boolean;
  expired: boolean;
}

async function insertSession(db: Pool | PoolClient, userId: string, familyId: string) {
  const token = newRefreshToken();
  await db.query(
    `INSERT INTO sessions (user_id, family_id, refresh_token_hash, expires_at)
     VALUES ($1, $2, $3, now() + make_interval(secs => $4))`,
    [userId, familyId, hashRefreshToken(token), REFRESH_TOKEN_SECONDS],
  );
  return token;
}

/** Starts a new session family (one per login) and returns its refresh token. */
export async function startSession(pool: Pool, userId: string) {
  await pool.query('DELETE FROM sessions WHERE user_id = $1 AND expires_at < now()', [userId]);
  return insertSession(pool, userId, randomUUID());
}

/**
 * Finds the session for a token and locks its whole family, so that a rotation,
 * a reuse check and a logout on one family can never overlap.
 */
async function lockSession(client: PoolClient, token: string) {
  const tokenHash = hashRefreshToken(token);
  await client.query(
    `SELECT pg_advisory_xact_lock(hashtextextended(family_id::text, 0))
     FROM sessions WHERE refresh_token_hash = $1`,
    [tokenHash],
  );
  // Read again now that the lock is held: another request may have just changed it.
  const { rows } = await client.query<SessionRow>(
    `SELECT id, user_id, family_id,
            revoked_at IS NOT NULL AS revoked, expires_at <= now() AS expired
     FROM sessions WHERE refresh_token_hash = $1`,
    [tokenHash],
  );
  return rows[0];
}

const revokeFamily = (client: PoolClient, familyId: string) =>
  client.query('UPDATE sessions SET revoked_at = now() WHERE family_id = $1 AND revoked_at IS NULL', [
    familyId,
  ]);

export type RotateResult =
  | { status: 'ok'; userId: string; refreshToken: string }
  | { status: 'invalid' }
  | { status: 'reused'; userId: string };

/** Swaps a refresh token for a new one. Reusing an old token revokes the whole family. */
export function rotateSession(pool: Pool, token: string): Promise<RotateResult> {
  return withTransaction(pool, async (client) => {
    const session = await lockSession(client, token);
    if (!session) return { status: 'invalid' };
    if (session.revoked) {
      await revokeFamily(client, session.family_id);
      return { status: 'reused', userId: session.user_id };
    }
    if (session.expired) return { status: 'invalid' };

    await client.query('UPDATE sessions SET revoked_at = now() WHERE id = $1', [session.id]);
    const refreshToken = await insertSession(client, session.user_id, session.family_id);
    return { status: 'ok', userId: session.user_id, refreshToken };
  });
}

export function endSession(pool: Pool, token: string): Promise<void> {
  return withTransaction(pool, async (client) => {
    const session = await lockSession(client, token);
    if (session) await revokeFamily(client, session.family_id);
  });
}
