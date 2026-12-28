import { QueryClient, QueryClientProvider } from '@tanstack/react-query';
import { useEffect, useState } from 'react';
import { Navigate, Route, Routes } from 'react-router';
import { GuestRoute, ProtectedRoute, SessionGate } from './components/RouteGuards';
import { restoreSession } from './lib/api';
import { LoginPage } from './pages/LoginPage';
import { RegisterPage } from './pages/RegisterPage';
import { TradePage } from './pages/TradePage';

export function App() {
  // authorizedRequest already handles 401s, so queries do not retry by themselves.
  const [queryClient] = useState(
    () => new QueryClient({ defaultOptions: { queries: { retry: false } } }),
  );
  useEffect(() => void restoreSession(), []);

  return (
    <QueryClientProvider client={queryClient}>
      <Routes>
        <Route element={<SessionGate />}>
          <Route element={<GuestRoute />}>
            <Route path="/login" element={<LoginPage />} />
            <Route path="/register" element={<RegisterPage />} />
          </Route>
          <Route element={<ProtectedRoute />}>
            <Route path="/trade" element={<TradePage />} />
          </Route>
          <Route path="*" element={<Navigate to="/trade" replace />} />
        </Route>
      </Routes>
    </QueryClientProvider>
  );
}
