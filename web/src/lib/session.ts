import { useSyncExternalStore } from 'react';

export interface User {
  id: string;
  email: string;
  role: 'user' | 'admin';
  createdAt: string;
}

export type Session =
  | { status: 'loading' }
  | { status: 'anonymous' }
  | { status: 'unavailable' }
  | { status: 'authenticated'; user: User; accessToken: string };

// The access token lives only in this variable. It is gone when the page closes.
let session: Session = { status: 'loading' };
const listeners = new Set<() => void>();

export const getSession = () => session;

export function setSession(next: Session) {
  session = next;
  listeners.forEach((notify) => notify());
}

function subscribe(listener: () => void) {
  listeners.add(listener);
  return () => listeners.delete(listener);
}

export const useSession = () => useSyncExternalStore(subscribe, getSession);
