import '@fontsource-variable/geist';
import { StrictMode } from 'react';
import { createRoot } from 'react-dom/client';
import './index.css';
import { Register } from './pages/Register';
import { VerifyEmail } from './pages/VerifyEmail';

const Page = window.location.pathname === '/verify-email' ? VerifyEmail : Register;

createRoot(document.getElementById('root')!).render(
  <StrictMode>
    <Page />
  </StrictMode>,
);
