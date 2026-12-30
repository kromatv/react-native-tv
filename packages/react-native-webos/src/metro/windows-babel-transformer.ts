import { runtimeTransformer } from './runtime-babel-transformer.ts';

export const { transform, getCacheKey } = runtimeTransformer('windows');
