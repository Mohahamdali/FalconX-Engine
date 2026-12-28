import { Navigate, Outlet, useLocation } from 'react-router';
import { restoreSession } from '../lib/api';
import { useSession } from '../lib/session';

/** Holds every page back until we know whether there is a session. */
export function SessionGate() {
  const { status } = useSession();
  if (status === 'loading') {
    return (
      <div role="status" className="grid min-h-dvh place-items-center text-muted">
        Restoring your session…
      </div>
    );
  }
  if (status === 'unavailable') {
    return (
      <main className="grid min-h-dvh place-content-center gap-4 p-6 text-center">
        <h1 className="type-display text-2xl">Can't reach FalconX</h1>
        <p className="text-muted">The server is not answering. Your session may still be active.</p>
        <button
          type="button"
          onClick={() => void restoreSession()}
          className="mx-auto h-11 cursor-pointer bg-amber px-6 font-bold text-ink hover:bg-amber-bright"
        >
          Try again
        </button>
      </main>
    );
  }
  return <Outlet />;
}

export function ProtectedRoute() {
  const { status } = useSession();
  const { pathname } = useLocation();
  if (status !== 'authenticated') return <Navigate to="/login" replace state={{ from: pathname }} />;
  return <Outlet />;
}

/** Login and register: people who are logged in go to the page they asked for. */
export function GuestRoute() {
  const { status } = useSession();
  const { state } = useLocation();
  if (status === 'authenticated') return <Navigate to={state?.from ?? '/trade'} replace />;
  return <Outlet />;
}
