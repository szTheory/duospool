#!/usr/bin/env perl
# SPDX-License-Identifier: Apache-2.0
# SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors
#
# mutant-enum.pl - list the refusal conditions of chosen C functions as mutants, one per disjunct, and write the mutated copy of one (REFU-03; scripts/mutant-sweep).
# usage: mutant-enum.pl FILE PATTERN...                    list: one TAB-separated line per mutant: file function nth form line start end condition
#        mutant-enum.pl --apply FILE FORM START END OUT    write FILE to OUT with the bytes [START, END) rewritten by FORM
#   PATTERN  a regex matched against a whole function name; a pattern that matches no function is an error.
#   A refusal statement is: a return of a DS_SNAPREF_ value other than NONE, return code; , a return of an LF_ status other than LF_OK, return 0; in an int
#   validator, same = 0u; or bad |= 1u; . The list is closed: in a listed function every return is a refusal statement, a success (DS_SNAPREF_NONE, LF_OK,
#   1 in an int validator), a predicate of an int validator or one of %allowed_return; a refusal token (DS_SNAPREF_ or LF_ other than the success) stands
#   only in a return that is a refusal statement; and bad and same are written only in the forms above. The conditions taken are: the condition of an if (or else if) whose controlled statement, or a statement of its
#   controlled block that is not inside a nested if or loop, is a refusal statement; the condition of a ternary in a return or in bad |= ; and the predicate
#   returned by an int validator. The mutants of a condition are every operand of every || chain at any parenthesis depth (&& for a predicate), and the
#   condition itself when its top level has no such chain; a condition that is a ternary counts each arm as a condition.
#   Forms: and0 rewrites D to ((D) && 0) (the refusal is taken when D is true); or1 rewrites it to ((D) || 1) (the refusal is the false arm). D is still
#   evaluated, so its stream reads and other side effects stay.
# stdout: the list, or  UNCOVERED_REFUSAL FILE LINE  for every refusal statement that no listed condition controls and for everything that breaks the
#   closed list above, or  ENUM_NO_FUNCTION FILE PATTERN .
# exit  : 0 listed or written | 2 an uncovered refusal, a pattern without a function, source that cannot be parsed, or a usage error
use strict;
use warnings;

sub fail { print STDERR "mutant-enum: @_\n"; exit 2; }

sub slurp {
    my ($path) = @_;
    open(my $fh, '<:raw', $path) or fail("cannot read $path");
    local $/;
    my $text = <$fh>;
    close($fh);
    return $text;
}

sub rewrite {
    my ($form, $d) = @_;
    return "(($d) && 0)" if $form eq 'and0';
    return "(($d) || 1)" if $form eq 'or1';
    fail("unknown form $form");
}

if (@ARGV && $ARGV[0] eq '--apply') {
    @ARGV == 6 or fail('usage: --apply FILE FORM START END OUT');
    my (undef, $file, $form, $start, $end, $out) = @ARGV;
    my $text = slurp($file);
    fail('offsets outside the file') unless $start =~ /\A\d+\z/ && $end =~ /\A\d+\z/ && $start < $end && $end <= length $text;
    substr($text, $start, $end - $start) = rewrite($form, substr($text, $start, $end - $start));
    open(my $fh, '>:raw', $out) or fail("cannot write $out");
    print {$fh} $text or fail("cannot write $out");
    close($fh) or fail("cannot write $out");
    exit 0;
}

@ARGV >= 2 or fail('usage: FILE PATTERN...');
my ($file, @patterns) = @ARGV;
my $src = slurp($file);

# comments and preprocessor lines are blanked and string and character literals become underscores (not blanks: a literal that ends a condition must
# not be trimmed off it); every offset and newline stays
my $m = $src;
$m =~ s{(/\*.*?\*/|//[^\n]*)|("(?:\\.|[^"\\\n])*"|'(?:\\.|[^'\\\n])*')}{
    my ($t, $fill) = defined $1 ? ($1, ' ') : ($2, '_');
    $t =~ s/[^\n]/$fill/g;
    $t
}ges;
$m =~ s{^([ \t]*\#(?:[^\n]*\\\n)*[^\n]*)}{ (my $t = $1) =~ s/[^\n]/ /g; $t }gme;
my $len = length $m;

my %close_of = ('(' => ')', '[' => ']', '{' => '}');
my %open_of = reverse %close_of;

# the offset of the bracket that closes the one at $i
sub match_forward {
    my ($i) = @_;
    my $open = substr($m, $i, 1);
    my $close = $close_of{$open} or fail("no bracket at offset $i");
    my $depth = 0;
    for (my $j = $i; $j < $len; $j++) {
        my $c = substr($m, $j, 1);
        $depth++ if $c eq $open;
        if ($c eq $close) {
            $depth--;
            return $j if $depth == 0;
        }
    }
    fail("unbalanced $open at offset $i");
}

sub skip_ws {
    my ($i) = @_;
    $i++ while $i < $len && substr($m, $i, 1) =~ /\s/;
    return $i;
}

sub trim_span {
    my ($s, $e) = @_;
    $s++ while $s < $e && substr($m, $s, 1) =~ /\s/;
    $e-- while $e > $s && substr($m, $e - 1, 1) =~ /\s/;
    return ($s, $e);
}

sub line_of {
    my ($i) = @_;
    return 1 + (substr($src, 0, $i) =~ tr/\n//);
}

# the spans of [s, e) between the top-level occurrences of $sep
sub split_top {
    my ($s, $e, $sep) = @_;
    my @parts;
    my $depth = 0;
    my $from = $s;
    my $n = length $sep;
    for (my $i = $s; $i < $e; $i++) {
        my $c = substr($m, $i, 1);
        if (exists $close_of{$c}) { $depth++; }
        elsif (exists $open_of{$c}) { $depth--; }
        elsif ($depth == 0 && substr($m, $i, $n) eq $sep) {
            push @parts, [trim_span($from, $i)];
            $i += $n - 1;
            $from = $i + 1;
        }
    }
    push @parts, [trim_span($from, $e)];
    return @parts;
}

# (question, colon) of the top-level ternary of [s, e), or nothing
sub find_ternary {
    my ($s, $e) = @_;
    my ($depth, $nest, $q) = (0, 0, undef);
    for (my $i = $s; $i < $e; $i++) {
        my $c = substr($m, $i, 1);
        if (exists $close_of{$c}) { $depth++; }
        elsif (exists $open_of{$c}) { $depth--; }
        elsif ($depth == 0 && $c eq '?') {
            if (defined $q) { $nest++; } else { $q = $i; }
        } elsif ($depth == 0 && $c eq ':' && defined $q) {
            return ($q, $i) if $nest == 0;
            $nest--;
        }
    }
    return;
}

# an expression without the casts and the parentheses that wrap the whole of it
sub bare {
    my ($t) = @_;
    $t =~ s/\A\s+|\s+\z//g;
    while (1) {
        next if $t =~ s/\A\(\s*(?:uint(?:8|16|32|64)_t|int|lf_status)\s*\)\s*//;
        if ($t =~ /\A\(/) {
            my ($depth, $at) = (0, -1);
            for my $i (0 .. length($t) - 1) {
                my $c = substr($t, $i, 1);
                $depth++ if $c eq '(';
                if ($c eq ')' && --$depth == 0) { $at = $i; last; }
            }
            if ($at == length($t) - 1) {
                $t = substr($t, 1, length($t) - 2);
                $t =~ s/\A\s+|\s+\z//g;
                next;
            }
        }
        last;
    }
    return $t;
}

sub is_refusal_value {
    my ($text, $int_fn) = @_;
    my $v = bare($text);
    return 1 if $v =~ /\bDS_SNAPREF_(?!NONE\b)\w+/;
    return 1 if $v =~ /\ALF_(?!OK\b)\w+\z/;
    return 1 if $v eq 'code';
    return 1 if $int_fn && $v =~ /\A0u?\z/;
    return 0;
}

sub is_success_value {
    my ($text, $int_fn) = @_;
    my $v = bare($text);
    return 1 if $v eq 'DS_SNAPREF_NONE' || $v eq 'LF_OK';
    return 1 if $int_fn && $v =~ /\A1u?\z/;
    return 0;
}

# the returns that are neither a success nor a refusal statement, by function and by value as written
my %allowed_return = (
    'duospool_restore' => { 'status_of(DUOSPOOL_DOMAIN_SNAPSHOT, code)' => 1 }, # the code of ds_checkpoint_restore as a public word, 0 on success
);

# a refusal by name; the successes DS_SNAPREF_NONE and LF_OK are none
my $refusal_token = qr/\b(?:DS_SNAPREF_(?!NONE\b)\w+|LF_(?!OK\b)[A-Z0-9_]+\b)/;

sub is_predicate {
    my ($v) = @_;
    (my $t = $v) =~ s/->|<<|>>/ /g;
    return $t =~ /==|!=|&&|\|\||<|>|\A\s*!/ ? 1 : 0;
}

# ---- statements ----

sub parse_stmt {
    my ($i) = @_;
    $i = skip_ws($i);
    fail('unexpected end of source') if $i >= $len;
    my $c = substr($m, $i, 1);
    if ($c eq '{') {
        my $end = match_forward($i);
        my @body;
        my $j = skip_ws($i + 1);
        while ($j < $end) {
            my $node = parse_stmt($j);
            push @body, $node;
            $j = skip_ws($node->{end});
        }
        return { type => 'block', body => \@body, start => $i, end => $end + 1 };
    }
    my $rest = substr($m, $i, 16);
    if ($rest =~ /\A(if|for|while|switch)\b/) {
        my $kw = $1;
        my $open = skip_ws($i + length $kw);
        substr($m, $open, 1) eq '(' or fail("$kw without ( at line " . line_of($i));
        my $close = match_forward($open);
        my $body = parse_stmt($close + 1);
        my $node = { type => ($kw eq 'if' ? 'if' : 'loop'), cond => [$open + 1, $close], then => $body, start => $i, end => $body->{end} };
        if ($kw eq 'if') {
            my $j = skip_ws($body->{end});
            if (substr($m, $j, 5) =~ /\Aelse\b/) {
                $node->{else} = parse_stmt($j + 4);
                $node->{end} = $node->{else}{end};
            }
        }
        return $node;
    }
    if ($rest =~ /\Ado\b/) {
        my $body = parse_stmt($i + 2);
        my $j = index($m, ';', match_forward(index($m, '(', $body->{end})));
        return { type => 'loop', then => $body, start => $i, end => $j + 1 };
    }
    pos($m) = $i;
    if ($m =~ /\G(?:case\b[^:;{}]*|default\s*|[A-Za-z_]\w*\s*):(?!:)/gc) {
        my $body = parse_stmt(pos($m));
        return { type => 'loop', then => $body, start => $i, end => $body->{end} };
    }
    my $depth = 0;
    for (my $j = $i; $j < $len; $j++) {
        my $d = substr($m, $j, 1);
        if (exists $close_of{$d}) { $depth++; }
        elsif (exists $open_of{$d}) { $depth--; }
        elsif ($d eq ';' && $depth == 0) {
            return { type => 'simple', start => $i, end => $j + 1 };
        }
    }
    fail('statement without an end at line ' . line_of($i));
}

# ---- conditions ----

# the operand spans of the condition [s, e) for the separator $op
sub operands {
    my ($s, $e, $op) = @_;
    ($s, $e) = trim_span($s, $e);
    fail('empty condition at line ' . line_of($s)) unless $e > $s;
    my @t = find_ternary($s, $e);
    return (operands($t[0] + 1, $t[1], $op), operands($t[1] + 1, $e, $op)) if @t; # the selector is not a check
    my @top = split_top($s, $e, $op);
    my @out = @top == 1 ? ([$s, $e]) : @top;
    for (my $i = $s; $i < $e; $i++) {
        next unless substr($m, $i, 1) eq '(';
        my $end = match_forward($i);
        for my $arg (split_top($i + 1, $end, ',')) {
            my @pieces = ($arg);
            my @q = find_ternary(@$arg);
            @pieces = ([trim_span($arg->[0], $q[0])], [trim_span($q[0] + 1, $q[1])], [trim_span($q[1] + 1, $arg->[1])]) if @q;
            for my $piece (@pieces) {
                my @ops = split_top($piece->[0], $piece->[1], $op);
                push @out, @ops if @ops > 1;
            }
        }
    }
    return @out;
}

my (@found, @uncovered, @refusal_returns);

sub take {
    my ($fn, $s, $e, $form, $op) = @_;
    push @found, map { { fn => $fn, start => $_->[0], end => $_->[1], form => $form } } operands($s, $e, $op);
}

# $gate is the if whose controlled statement this is (directly or through blocks); undef where no condition controls the statement
sub walk {
    my ($node, $gate, $fn, $int_fn, $ifs) = @_;
    my $type = $node->{type};
    if ($type eq 'block') {
        walk($_, $gate, $fn, $int_fn, $ifs) for @{ $node->{body} };
        return;
    }
    if ($type eq 'if') {
        push @$ifs, $node;
        walk($node->{then}, $node, $fn, $int_fn, $ifs);
        walk($node->{else}, undef, $fn, $int_fn, $ifs) if $node->{else};
        return;
    }
    if ($type eq 'loop') {
        walk($node->{then}, undef, $fn, $int_fn, $ifs);
        return;
    }
    my ($s, $e) = ($node->{start}, $node->{end} - 1);
    my $text = substr($m, $s, $e - $s);
    my ($kind, $from);
    if ($text =~ /\A(return\b\s*)/) { ($kind, $from) = ('return', $s + length $1); }
    elsif ($text =~ /\A(bad\s*\|=\s*)/) { ($kind, $from) = ('bad', $s + length $1); }
    elsif ($text =~ /\Asame\s*=\s*0u?\s*\z/) { $kind = 'same'; }
    else {
        push @uncovered, line_of($s) if $text =~ /\A(?:bad|same)\s*(?:[-+&^]|<<|>>)?=(?!=)/; # another write of a refusal accumulator
        return;
    }
    my $plain = 0;
    if ($kind eq 'same') {
        $plain = 1;
    } else {
        my ($es, $ee) = trim_span($from, $e);
        return if $es >= $ee;
        my $expr = substr($m, $es, $ee - $es);
        my @t = find_ternary($es, $ee);
        if (@t) {
            my $yes = substr($m, $t[0] + 1, $t[1] - $t[0] - 1);
            my $no = substr($m, $t[1] + 1, $ee - $t[1] - 1);
            if ("$yes$no" =~ /\?/) {
                push @uncovered, line_of($s);
                return;
            }
            my ($yes_ref, $no_ref);
            if ($kind eq 'bad') {
                ($yes_ref, $no_ref) = (bare($yes) =~ /\A1u?\z/ ? 1 : 0, bare($no) =~ /\A1u?\z/ ? 1 : 0);
                if (!($yes_ref || $no_ref) || grep({ bare($_) !~ /\A[01]u?\z/ } $yes, $no)) {
                    push @uncovered, line_of($s);
                    return;
                }
            } else {
                ($yes_ref, $no_ref) = (is_refusal_value($yes, $int_fn), is_refusal_value($no, $int_fn));
                if ((!$yes_ref && !is_success_value($yes, $int_fn)) || (!$no_ref && !is_success_value($no, $int_fn))) {
                    push @uncovered, line_of($s);
                    return;
                }
                return unless $yes_ref || $no_ref;
                push @refusal_returns, [$s, $e];
            }
            take($fn, $es, $t[0], $yes_ref ? 'and0' : 'or1', '||');
            return;
        }
        if ($kind eq 'bad') {
            if (bare($expr) !~ /\A1u?\z/) {
                push @uncovered, line_of($s);
                return;
            }
            $plain = 1;
        } elsif (is_refusal_value($expr, $int_fn)) {
            push @refusal_returns, [$s, $e];
            $plain = 1;
        } elsif (!is_success_value($expr, $int_fn)) {
            (my $value = $expr) =~ s/\s+/ /g;
            return if $allowed_return{$fn}{$value};
            if (!$int_fn || !is_predicate($expr) || split_top($es, $ee, '||') > 1) {
                push @uncovered, line_of($s);
                return;
            }
            take($fn, $es, $ee, 'or1', '&&');
            return;
        }
    }
    return unless $plain;
    if ($gate) { $gate->{refuses} = 1; }
    else { push @uncovered, line_of($s); }
}

# ---- functions ----

my %matched;
my $prev = 0;
for (my $i = 0; $i < $len; $i++) {
    my $c = substr($m, $i, 1);
    if ($c eq ';') {
        $prev = $i + 1;
        next;
    }
    next unless $c eq '{';
    my $end = match_forward($i);
    my $j = $i - 1;
    $j-- while $j >= 0 && substr($m, $j, 1) =~ /\s/;
    if ($j >= 0 && substr($m, $j, 1) eq ')') {
        my $depth = 0;
        for (; $j >= 0; $j--) {
            my $d = substr($m, $j, 1);
            $depth++ if $d eq ')';
            last if $d eq '(' && --$depth == 0;
        }
        my $head = substr($m, $prev, $j - $prev);
        if ($head =~ /\A(.*?)([A-Za-z_]\w*)\s*\z/s) {
            my ($type, $name) = ($1, $2);
            my @hit = grep { $name =~ /\A(?:$_)\z/ } @patterns;
            if (@hit) {
                $matched{$_} = 1 for @hit;
                my $int_fn = $type =~ /\bint\b/ ? 1 : 0;
                my @ifs;
                @refusal_returns = ();
                walk(parse_stmt($i), undef, $name, $int_fn, \@ifs);
                take($name, @{ $_->{cond} }, 'and0', '||') for grep { $_->{refuses} } @ifs;
                my $body = substr($m, $i, $end - $i);
                while ($body =~ /$refusal_token/g) {
                    my $at = $i + $-[0];
                    push @uncovered, line_of($at) unless grep { $_->[0] <= $at && $at < $_->[1] } @refusal_returns;
                }
            }
        }
    }
    $i = $end;
    $prev = $end + 1;
}

my @missing = grep { !$matched{$_} } @patterns;
if (@missing) {
    print "ENUM_NO_FUNCTION $file $_\n" for @missing;
    exit 2;
}
if (@uncovered) {
    my %line = map { $_ => 1 } @uncovered;
    print "UNCOVERED_REFUSAL $file $_\n" for sort { $a <=> $b } keys %line;
    exit 2;
}

my %nth;
for my $f (sort { $a->{start} <=> $b->{start} || $b->{end} <=> $a->{end} } @found) {
    (my $cond = substr($src, $f->{start}, $f->{end} - $f->{start})) =~ s/\s+/ /g;
    my $n = ++$nth{ $f->{fn} }{$cond};
    print join("\t", $file, $f->{fn}, $n, $f->{form}, line_of($f->{start}), $f->{start}, $f->{end}, $cond), "\n";
}
exit 0;
