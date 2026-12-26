/-
Definitions from Formal Conjectures, Copyright 2025 The Formal Conjectures Authors,
under the Apache License, version 2.0. https://www.apache.org/licenses/LICENSE-2.0
Two witnesses only. Exhaustiveness below the cutoff is a separate computation.
-/
import Mathlib.Algebra.BigOperators.Ring.Finset
import Mathlib.Algebra.GCDMonoid.Finset
import Mathlib.Algebra.GCDMonoid.Nat
import Mathlib.Data.Nat.PrimeFin
import Mathlib.Tactic.NormNum

@[reducible] def Finset.Coprime (S : Finset ℕ) : Prop := S.gcd id = 1
def Nat.Full (k : ℕ) (n : ℕ) : Prop := ∀ p ∈ n.primeFactors, p^k ∣ n

namespace Erdos939

def Erdos939Sums (r : ℕ) :=
    {S : Finset ℕ | S.card = r - 2 ∧ S.Coprime ∧ r.Full (∑ s ∈ S, s) ∧
      ∀ s ∈ S, 0 < s ∧ r.Full s}

def small : Finset ℕ := {2^5 * 17^6, 7^11, 2^5 * 3^6 * 7^8}
def cambie : Finset ℕ := {2^8 * 3^10 * 5^7, 2^12 * 23^6, 11^5 * 13^5}

set_option maxRecDepth 8192
set_option maxHeartbeats 1000000

theorem first :
    small ∈ Erdos939Sums 5 ∧ (∑ a ∈ small, a) = 3^7 * 13^7 := by
  simp only [Set.mem_ofPred_eq,Erdos939Sums,small,Finset.Coprime,Nat.Full]
  decide +kernel

theorem second :
    cambie ∈ Erdos939Sums 5 ∧ (∑ a ∈ cambie, a) = 3^7 * 61^5 := by
  simp only [Set.mem_ofPred_eq,Erdos939Sums,cambie,Finset.Coprime,Nat.Full]
  decide +kernel

theorem different : small ≠ cambie := by
  intro h
  have he := first.2
  rw [h,second.2] at he
  norm_num at he

end Erdos939
#print axioms Erdos939.first
#print axioms Erdos939.second
#print axioms Erdos939.different
