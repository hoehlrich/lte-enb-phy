% Known vectors for the segmentation block

rng(1);

lengths = [24 40 41 512 513 1024 1025 2048 2049 6144 6145 12240 12241];

for n = lengths
    bits = randi([0 1], n, 1);
    vec.write(sprintf('coding/segment_b%d_in', n), bits, 'u8')
    cbs = lteCodeBlockSegment(bits);
    if ~iscell(cbs), cbs = {cbs}; end
    for r = 1:numel(cbs)
        name = sprintf('coding/segment_b%d_r%d', n, r - 1);
        cfg = struct('length', n, 'num_blocks', numel(cbs), 'block', r - 1);
        vec.write(name, cbs{r}, 'i32', cfg);
    end
end