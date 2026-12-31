import { useEffect, useState } from 'react';

interface Candle {
  open: number;
  high: number;
  low: number;
  close: number;
}

const CANDLES = 34;
const TICKS_PER_CANDLE = 8;

function startMarket() {
  const candles: Candle[] = [];
  let open = 17800;
  for (let i = 0; i < CANDLES; i++) {
    const close = open + Math.round(130 * Math.sin(i * 0.9) + 90 * Math.sin(i * 0.31) + 22);
    const wick = 30 + ((i * 37) % 70);
    candles.push({
      open,
      close,
      high: Math.max(open, close) + wick,
      low: Math.min(open, close) - (100 - wick),
    });
    open = close;
  }
  return { tick: 0, candles };
}

function nextTick({ tick, candles }: ReturnType<typeof startMarket>) {
  const last = candles[candles.length - 1]!;
  const close = last.close + Math.round((Math.random() - 0.5) * 90);
  if ((tick + 1) % TICKS_PER_CANDLE === 0) {
    const candle = {
      open: last.close,
      close,
      high: Math.max(last.close, close),
      low: Math.min(last.close, close),
    };
    return { tick: tick + 1, candles: [...candles.slice(1), candle] };
  }
  const moved = {
    ...last,
    close,
    high: Math.max(last.high, close),
    low: Math.min(last.low, close),
  };
  return { tick: tick + 1, candles: [...candles.slice(0, -1), moved] };
}

const money = (cents: number) => (cents / 100).toFixed(2);

function Orders({ price, tick, side }: { price: number; tick: number; side: 'buy' | 'sell' }) {
  const buy = side === 'buy';
  const rows = [1, 2, 3, 4].map((level) => ({
    price: price + (buy ? -7 : 7) * level,
    size: 12 + ((tick * 13 + level * 41 + (buy ? 17 : 0)) % 80),
  }));
  return (
    <div>
      <p className="mb-2 px-2 text-xs text-muted">{buy ? 'Buyers' : 'Sellers'}</p>
      {rows.map((row, i) => (
        <div key={i} className="relative flex justify-between px-2 py-1 text-sm tabular-nums">
          <span
            className={`absolute inset-y-0.5 left-0 rounded transition-[width] duration-700 ${
              buy ? 'bg-up/15' : 'bg-down/15'
            }`}
            style={{ width: `${row.size}%` }}
          />
          <span className={`relative ${buy ? 'text-up' : 'text-down'}`}>{money(row.price)}</span>
          <span className="relative">{row.size}</span>
        </div>
      ))}
    </div>
  );
}

export function MarketPreview() {
  const [market, setMarket] = useState(startMarket);

  useEffect(() => {
    if (window.matchMedia('(prefers-reduced-motion: reduce)').matches) return;
    const timer = setInterval(() => setMarket(nextTick), 900);
    return () => clearInterval(timer);
  }, []);

  const { candles, tick } = market;
  const price = candles[candles.length - 1]!.close;
  const top = Math.max(...candles.map((candle) => candle.high)) + 60;
  const bottom = Math.min(...candles.map((candle) => candle.low)) - 60;
  const y = (value: number) => ((top - value) / (top - bottom)) * 100;

  return (
    <div aria-hidden="true" className="rounded-3xl border border-line bg-panel/80 p-6">
      <div className="flex items-start justify-between">
        <div>
          <p className="text-sm text-muted">FALCON / USD</p>
          <p data-testid="price" className="mt-1 text-4xl font-medium tracking-tight tabular-nums">
            {money(price)}
          </p>
        </div>
        <span className="rounded-full bg-field px-3 py-1 text-xs text-muted">Example market</span>
      </div>

      <div className="relative mt-5 mr-14 h-[clamp(9rem,28dvh,18rem)]">
        <svg viewBox="0 0 100 100" preserveAspectRatio="none" className="h-full w-full">
          {candles.map((candle, i) => {
            const step = 100 / CANDLES;
            const x = i * step + step / 2;
            const color = candle.close >= candle.open ? 'fill-up stroke-up' : 'fill-down stroke-down';
            return (
              <g key={i} className={color}>
                <line
                  x1={x}
                  x2={x}
                  y1={y(candle.high)}
                  y2={y(candle.low)}
                  vectorEffect="non-scaling-stroke"
                />
                <rect
                  x={x - step * 0.32}
                  width={step * 0.64}
                  y={y(Math.max(candle.open, candle.close))}
                  height={Math.max(Math.abs(y(candle.open) - y(candle.close)), 0.6)}
                  stroke="none"
                />
              </g>
            );
          })}
        </svg>
        <div
          className="absolute inset-x-0 border-t border-dashed border-up/50 transition-[top] duration-500"
          style={{ top: `${y(price)}%` }}
        >
          <span className="absolute left-full -translate-y-1/2 rounded-md bg-up px-1.5 py-0.5 text-xs font-semibold text-ink tabular-nums">
            {money(price)}
          </span>
        </div>
      </div>

      <div className="mt-5 grid grid-cols-2 gap-6 border-t border-line pt-4 [@media(max-height:840px)]:hidden">
        <Orders side="buy" price={price} tick={tick} />
        <Orders side="sell" price={price} tick={tick} />
      </div>
    </div>
  );
}
