import type { ReactNode } from 'react';
import { Brand } from './Brand';
import { MarketPreview } from './MarketPreview';

export function PageLayout({ children }: { children: ReactNode }) {
  return (
    <div className="glow grid min-h-dvh lg:grid-cols-[1.15fr_1fr]">
      <aside className="hidden lg:block">
        <div className="sticky top-0 flex h-dvh flex-col justify-between gap-8 p-10 xl:p-14">
          <Brand className="text-xl" />
          <div className="animate-rise">
            <p className="type-display mb-8 text-5xl leading-[1.02] xl:text-6xl">
              Learn to trade
              <br />
              before it costs you.
            </p>
            <MarketPreview />
          </div>
        </div>
      </aside>

      <main className="flex flex-col px-5 py-8 sm:px-10 lg:justify-center">
        <Brand className="mb-10 text-xl lg:hidden" />
        <div className="mx-auto w-full max-w-lg animate-rise sm:rounded-3xl sm:border sm:border-line sm:bg-panel sm:p-8">
          {children}
        </div>
      </main>
    </div>
  );
}
