import { useMutation, useQuery, useQueryClient } from '@tanstack/react-query';
import { Brand } from '../components/Brand';
import { getMe, logout } from '../lib/api';
import { useSession } from '../lib/session';

function Panel({ title, className = '' }: { title: string; className?: string }) {
  return (
    <section aria-label={title} className={`flex min-h-44 flex-col bg-panel ${className}`}>
      <h2 className="border-b border-line px-4 py-3 text-sm font-semibold">{title}</h2>
      <p className="grid flex-1 place-items-center p-4 text-sm text-muted">Coming soon</p>
    </section>
  );
}

export function TradePage() {
  const session = useSession();
  const user = session.status === 'authenticated' ? session.user : undefined;
  const queryClient = useQueryClient();
  const me = useQuery({ queryKey: ['me', user?.id], queryFn: getMe, initialData: user });
  const signOut = useMutation({ mutationFn: logout, onSuccess: () => queryClient.clear() });

  return (
    <div className="flex min-h-dvh flex-col">
      <header className="flex h-14 items-center gap-4 border-b border-line px-4">
        <Brand className="text-lg" />
        <span className="hidden border border-line px-2 py-0.5 text-xs text-muted sm:inline">
          Paper trading
        </span>
        <span className="ml-auto min-w-0 truncate font-mono text-sm text-muted">
          {me.data?.email}
        </span>
        <button
          type="button"
          onClick={() => signOut.mutate()}
          disabled={signOut.isPending}
          className="h-9 shrink-0 cursor-pointer border border-edge px-3 text-sm font-semibold hover:border-text disabled:opacity-60"
        >
          {signOut.isPending ? 'Logging out…' : 'Log out'}
        </button>
      </header>
      {signOut.error && (
        <p role="alert" className="border-b border-danger/50 bg-danger/10 px-4 py-2 text-sm text-danger">
          You are still logged in. {signOut.error.message}
        </p>
      )}
      <main className="grid flex-1 gap-px bg-line md:grid-cols-2 lg:grid-cols-[1fr_280px_300px] lg:grid-rows-[1fr_240px]">
        <h1 className="sr-only">Trade</h1>
        <Panel title="Chart" className="min-h-72 md:col-span-2 lg:col-span-1" />
        <Panel title="Order book" />
        <Panel title="Order form" />
        <Panel title="Open orders" className="md:col-span-2 lg:col-span-3" />
      </main>
    </div>
  );
}
