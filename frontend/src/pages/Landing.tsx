import { useEffect, useState } from 'react';
import { Brand } from '../components/Brand';
import { MarketPreview } from '../components/MarketPreview';
import { getMe, logout, type User } from '../lib/api';
import { goHome } from '../lib/page';

const IDEAS = [
  {
    title: 'You choose the price',
    text: 'A limit order says the most you will pay, or the least you will accept. It waits until someone agrees.',
  },
  {
    title: 'Everyone waits in one list',
    text: 'The order book shows all buyers and sellers. The best price goes first. At the same price, the earliest order wins.',
  },
  {
    title: 'A trade is a match',
    text: 'When a buyer and a seller agree on a price, they trade. That price becomes the new market price.',
  },
];

function Welcome() {
  return (
    <>
      <h1 className="type-display text-5xl leading-[1.02] sm:text-6xl xl:text-7xl">
        Learn to trade before it costs you.
      </h1>
      <p className="mt-6 max-w-md text-lg text-muted">
        FalconX is a trading platform with fake money. Make your mistakes here, where they are free.
      </p>
      <div className="mt-8 flex flex-wrap gap-3">
        <a href="/register" className="btn-primary">
          Create your account
        </a>
        <a href="/login" className="btn-outline">
          Log in
        </a>
      </div>
    </>
  );
}

function Hello({ user }: { user: User }) {
  return (
    <>
      <h1 className="type-display text-5xl leading-[1.02] break-words sm:text-6xl xl:text-7xl">
        Hello, {user.first_name}.
      </h1>
      <p className="mt-6 max-w-md text-lg text-muted">
        Your account is ready. Trading is not open yet: it is the next part of FalconX we are
        building.
      </p>
      <p className="mt-8 text-sm break-words text-muted">Logged in as {user.email}</p>
    </>
  );
}

export function Home() {
  const [user, setUser] = useState<User | null>(null);
  const [loading, setLoading] = useState(true);
  const [logoutError, setLogoutError] = useState('');

  useEffect(() => {
    getMe().then((found) => {
      setUser(found);
      setLoading(false);
    });
  }, []);

  async function leave() {
    const result = await logout();
    if (result.ok) goHome();
    else setLogoutError(result.message);
  }

  return (
    <div className="glow min-h-dvh">
      <div className="mx-auto max-w-7xl px-5 sm:px-10">
        <header className="flex h-20 items-center justify-between gap-4">
          <Brand className="text-xl" />
          {user && (
            <button type="button" onClick={leave} className="btn-outline">
              Log out
            </button>
          )}
          {!user && !loading && (
            <a href="/login" className="link">
              Log in
            </a>
          )}
        </header>
        <p role="alert" className="text-right text-sm text-down">
          {logoutError}
        </p>

        <main>
          <section className="grid items-center gap-12 py-10 lg:min-h-[calc(100dvh-9rem)] lg:grid-cols-[1fr_1.1fr]">
            <div className="min-w-0">
              {!loading && (
                <div className="animate-rise">{user ? <Hello user={user} /> : <Welcome />}</div>
              )}
            </div>
            <div className="min-w-0 animate-rise">
              <MarketPreview />
            </div>
          </section>

          <section className="border-t border-line py-16">
            <h2 className="type-display text-3xl">How a market works</h2>
            <div className="mt-8 grid gap-10 md:grid-cols-3">
              {IDEAS.map((idea) => (
                <div key={idea.title}>
                  <h3 className="text-lg font-semibold">{idea.title}</h3>
                  <p className="mt-2 text-muted">{idea.text}</p>
                </div>
              ))}
            </div>
          </section>
        </main>

        <footer className="border-t border-line py-8 text-sm text-muted">
          FalconX uses fake money only. No real money goes in or out.
        </footer>
      </div>
    </div>
  );
}
