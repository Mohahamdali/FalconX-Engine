import { defineConfig } from 'vitest/config';

export default defineConfig({
  test: { fsModuleCache: false, include: ['test/**/*.test.ts'], hookTimeout: 30_000, testTimeout: 20_000 },
});
