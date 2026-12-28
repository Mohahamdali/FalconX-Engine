import { Algorithm, hash, verify, type Options } from '@node-rs/argon2';

// OWASP-recommended argon2id settings: 19 MiB, 2 passes, 1 lane.
const OPTIONS: Options = {
  algorithm: Algorithm.Argon2id,
  memoryCost: 19_456,
  timeCost: 2,
  parallelism: 1,
};

export const hashPassword = (password: string) => hash(password, OPTIONS);

const dummyHash = hashPassword('no account uses this password');

/**
 * Checks a password. Without a stored hash (unknown email) it still does the
 * same argon2 work, so response time does not show whether the account exists.
 */
export async function checkPassword(storedHash: string | undefined, password: string) {
  const matches = await verify(storedHash ?? (await dummyHash), password);
  return storedHash !== undefined && matches;
}
