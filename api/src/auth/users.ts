import type { Pool } from '../db.js';

export interface User {
  id: string;
  email: string;
  role: 'user' | 'admin';
  createdAt: string;
}

interface UserRow {
  id: string;
  email: string;
  role: 'user' | 'admin';
  created_at: Date;
}

const toUser = (r: UserRow): User => ({
  id: r.id,
  email: r.email,
  role: r.role,
  createdAt: r.created_at.toISOString(),
});

/** Returns null when the email is already registered. The role is always the database default. */
export async function createUser(pool: Pool, email: string, passwordHash: string) {
  const { rows } = await pool.query<UserRow>(
    `INSERT INTO users (email, password_hash) VALUES ($1, $2)
     ON CONFLICT (lower(email)) DO NOTHING
     RETURNING id, email, role, created_at`,
    [email, passwordHash],
  );
  return rows[0] ? toUser(rows[0]) : null;
}

export async function findUserByEmail(pool: Pool, email: string) {
  const { rows } = await pool.query<UserRow & { password_hash: string }>(
    `SELECT id, email, role, created_at, password_hash FROM users WHERE lower(email) = lower($1)`,
    [email],
  );
  return rows[0] ? { user: toUser(rows[0]), passwordHash: rows[0].password_hash } : null;
}

export async function findUserById(pool: Pool, id: string) {
  const { rows } = await pool.query<UserRow>(
    'SELECT id, email, role, created_at FROM users WHERE id = $1',
    [id],
  );
  return rows[0] ? toUser(rows[0]) : null;
}
