export function checkEmail(email = '') {
  if (!email.trim()) return 'Email is required.';
  if (!/^\S+@\S+\.\S+$/.test(email.trim())) return 'Email is not valid.';
  return '';
}

export function checkNewPassword(password = '') {
  if (!password) return 'Password is required.';
  if (password.length < 10) return 'Use at least 10 characters.';
  return '';
}

export function onlyErrors(errors: Record<string, string>) {
  return Object.fromEntries(Object.entries(errors).filter(([, message]) => message));
}
