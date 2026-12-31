import { useRef, useState, type FormEvent } from 'react';
import type { Result, Values } from './api';

export function useForm(check: (values: Values) => Values, send: (values: Values) => Promise<Result>) {
  const ref = useRef<HTMLFormElement>(null);
  const [values, setValues] = useState<Values>({});
  const [errors, setErrors] = useState<Values>({});
  const [result, setResult] = useState<Result | null>(null);
  const [sending, setSending] = useState(false);

  function showErrors(found: Values) {
    setErrors(found);
    const fields = Array.from(ref.current!.elements) as HTMLInputElement[];
    fields.find((field) => found[field.name])?.focus();
  }

  async function onSubmit(event: FormEvent) {
    event.preventDefault();
    if (sending) return;

    const current = Object.fromEntries(new FormData(ref.current!)) as Values;
    const found = check(current);
    setResult(null);
    showErrors(found);
    if (Object.keys(found).length > 0) return;

    setSending(true);
    const answer = await send(current);
    setSending(false);
    setValues(current);
    setResult(answer);
    if (!answer.ok && answer.field) showErrors({ [answer.field]: answer.message });
  }

  function onInput(event: FormEvent) {
    const { name } = event.target as HTMLInputElement;
    if (errors[name]) setErrors({ ...errors, [name]: '' });
  }

  return {
    props: { ref, onSubmit, onInput, noValidate: true, className: 'space-y-4' },
    values,
    errors,
    result,
    sending,
    formError: result && !result.ok && !result.field ? result.message : '',
  };
}
