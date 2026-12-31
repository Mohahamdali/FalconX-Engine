interface Props {
  label: string;
  sendingLabel: string;
  sending: boolean;
  error: string;
}

export function SubmitButton({ label, sendingLabel, sending, error }: Props) {
  return (
    <>
      <div role="alert">
        {error && (
          <p className="rounded-xl border border-down/50 bg-down/10 px-4 py-3 text-sm text-down">
            {error}
          </p>
        )}
      </div>
      <button type="submit" aria-disabled={sending} className="btn-primary w-full">
        {sending ? sendingLabel : label}
      </button>
    </>
  );
}
