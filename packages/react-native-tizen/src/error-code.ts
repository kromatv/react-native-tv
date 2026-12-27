import { z } from 'zod';

const errorSchema = z.object({ code: z.string() });

/** Whether `error` is a system error with `code`, such as `ENOENT`. */
export function hasErrorCode(error: unknown, code: string): boolean {
  const parsed = errorSchema.safeParse(error);
  return parsed.success && parsed.data.code === code;
}
