import { act, render, screen } from '@testing-library/react';
import { afterEach, beforeEach, expect, test, vi } from 'vitest';
import { MarketPreview } from '../components/MarketPreview';

beforeEach(() => {
  vi.useFakeTimers();
  vi.spyOn(Math, 'random').mockReturnValue(1);
});

afterEach(() => {
  vi.useRealTimers();
  vi.restoreAllMocks();
});

const price = () => Number(screen.getByTestId('price').textContent);

test('the example price moves', () => {
  render(<MarketPreview />);
  const before = price();
  act(() => vi.advanceTimersByTime(900 * 20));
  expect(price()).toBeCloseTo(before + 9);
});

test('the example price stays still for people who turn off motion', () => {
  vi.spyOn(window, 'matchMedia').mockReturnValue({ matches: true } as MediaQueryList);
  render(<MarketPreview />);
  const before = price();
  act(() => vi.advanceTimersByTime(900 * 20));
  expect(price()).toBe(before);
});
